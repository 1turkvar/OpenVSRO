//! Crash reporting (not in Replace.Certification): panics are sent to a Sentry intake.
//!
//! The DSN (`https://<public key>@<host>/<project>`) comes from, in this order: the
//! `CrashReportDsn` element of Certification.xml, the environment variable
//! `OPENVSRO_SENTRY_DSN`, the DSN compiled in (`OPENVSRO_SENTRY_DSN` at build time; CI sets it).
//! The first value given decides; `off` or `0` turns reporting off. Without any value nothing is
//! sent. The release is `OPENVSRO_RELEASE` at build time (CI: `openvsro@vX.Y.Z`), else `dev`.

/// The DSN compiled in (CI: the project's intake), if any.
pub const COMPILED_DSN: Option<&str> = option_env!("OPENVSRO_SENTRY_DSN");

/// The release the reports name.
pub const RELEASE: &str = match option_env!("OPENVSRO_RELEASE") {
    Some(r) => r,
    None => "dev",
};

/// The DSN to use: the first non-empty value of `config`, `env`, `compiled`; `None` when there is
/// none or it is `off` / `0`.
pub fn resolve_dsn(config: Option<&str>, env: Option<&str>, compiled: Option<&str>)
                   -> Option<String> {
    let value = [config, env, compiled]
        .into_iter()
        .flatten()
        .map(str::trim)
        .find(|v| !v.is_empty())?;
    if value.eq_ignore_ascii_case("off") || value == "0" {
        None
    } else {
        Some(value.to_string())
    }
}

/// Starts reporting with the DSN of `config_dsn` / the environment / the build. Keep the guard
/// until the process ends: dropping it sends what is still queued (at most 2 seconds).
pub fn init(config_dsn: Option<&str>) -> Option<sentry::ClientInitGuard> {
    let env = std::env::var("OPENVSRO_SENTRY_DSN").ok();
    let dsn = resolve_dsn(config_dsn, env.as_deref(), COMPILED_DSN)?;
    let dsn: sentry::types::Dsn = match dsn.parse() {
        Ok(d) => d,
        Err(e) => {
            warn!("CrashReport", "CrashReportDsn is not a valid DSN ({}): crash reports off", e);
            return None;
        }
    };
    let guard = sentry::init(sentry::ClientOptions {
        dsn: Some(dsn),
        release: Some(RELEASE.into()),
        environment: Some("production".into()),
        shutdown_timeout: std::time::Duration::from_secs(2),
        ..Default::default()
    });
    sentry::configure_scope(|scope| scope.set_tag("module", "CertificationServer"));
    info!("CrashReport", "crash reports on (release {})", RELEASE);
    Some(guard)
}

#[cfg(test)]
mod tests {
    use super::resolve_dsn;

    #[test]
    fn precedence() {
        let d = |s: &str| Some(s.to_string());
        assert_eq!(resolve_dsn(Some("https://a@x/1"), Some("https://b@x/2"), Some("https://c@x/3")),
                   d("https://a@x/1"));
        assert_eq!(resolve_dsn(None, Some("https://b@x/2"), Some("https://c@x/3")),
                   d("https://b@x/2"));
        assert_eq!(resolve_dsn(Some(" "), None, Some("https://c@x/3")), d("https://c@x/3"));
        assert_eq!(resolve_dsn(Some("OFF"), None, Some("https://c@x/3")), None);
        assert_eq!(resolve_dsn(None, Some("0"), Some("https://c@x/3")), None);
        assert_eq!(resolve_dsn(None, None, None), None);
    }
}
