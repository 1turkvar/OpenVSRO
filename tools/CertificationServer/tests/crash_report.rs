//! Crash reporting: a panic reaches a Sentry intake on 127.0.0.1 (a plain HTTP listener that
//! accepts the envelope POST like Sentry's /api/<project>/envelope/).

use std::io::{Read, Write};
use std::net::TcpListener;
use std::sync::mpsc;
use std::time::Duration;

use certification_server::crash_report;

/// Accepts requests until one carries an event; returns its request line and body.
fn serve(listener: TcpListener, tx: mpsc::Sender<(String, String)>) {
    for stream in listener.incoming() {
        let Ok(mut s) = stream else { continue };
        s.set_read_timeout(Some(Duration::from_secs(5))).ok();
        let mut data = Vec::new();
        let mut buf = [0u8; 8192];
        let (head_end, length) = loop {
            let n = s.read(&mut buf).unwrap_or(0);
            if n == 0 {
                return;
            }
            data.extend_from_slice(&buf[..n]);
            if let Some(i) = data.windows(4).position(|w| w == b"\r\n\r\n") {
                let head = String::from_utf8_lossy(&data[..i]).to_ascii_lowercase();
                let length = head.lines()
                    .find_map(|l| l.strip_prefix("content-length:"))
                    .and_then(|v| v.trim().parse::<usize>().ok())
                    .unwrap_or(0);
                break (i + 4, length);
            }
        };
        while data.len() < head_end + length {
            let n = s.read(&mut buf).unwrap_or(0);
            if n == 0 {
                break;
            }
            data.extend_from_slice(&buf[..n]);
        }
        s.write_all(b"HTTP/1.1 200 OK\r\nContent-Length: 2\r\nConnection: close\r\n\r\n{}").ok();
        let head = String::from_utf8_lossy(&data[..head_end]).to_string();
        let body = String::from_utf8_lossy(&data[head_end..]).to_string();
        let line = head.lines().next().unwrap_or("").to_string();
        if body.contains("\"type\":\"event\"") {
            tx.send((line, body)).ok();
            return;
        }
    }
}

#[test]
fn panic_is_reported() {
    let listener = TcpListener::bind("127.0.0.1:0").unwrap();
    let port = listener.local_addr().unwrap().port();
    let (tx, rx) = mpsc::channel();
    std::thread::spawn(move || serve(listener, tx));

    let dsn = format!("http://testkey@127.0.0.1:{}/42", port);
    let guard = crash_report::init(Some(&dsn)).expect("reporting on");
    let r = std::thread::spawn(|| panic!("crash report test panic")).join();
    assert!(r.is_err());
    drop(guard); // sends what is queued

    let (line, body) = rx.recv_timeout(Duration::from_secs(10)).expect("no event received");
    assert!(line.starts_with("POST /api/42/envelope/"), "{}", line);
    assert!(body.contains("crash report test panic"));
    assert!(body.contains(crash_report::RELEASE));
}

#[test]
fn off_disables() {
    assert!(crash_report::init(Some("off")).is_none());
}
