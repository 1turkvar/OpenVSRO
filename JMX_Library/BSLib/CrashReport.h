#pragma once

#include <windows.h>

// Not in the original: crash reporting. The minidumps of crashes and asserts are sent to a
// Sentry / Breakpad compatible minidump intake (HTTP POST multipart/form-data, the dump in the
// field "upload_file_minidump", the fields "release", "environment", "module", "kind" and for
// asserts "assert_text", "assert_file", "assert_line", "suppressed_count").
//
// On by default: the URL comes from the configuration (the servers: the CrashReportURL line of
// Server.cfg; the client and the launcher: URL= in Setting\CrashReport.ini) and, when that names
// none, from CRASH_REPORT_URL (a define, targets.py option; CI compiles the project's intake in).
// "off" or "0" as the configured value turns it off. Without a URL (local builds without the
// option and no configuration) every function below returns at once and no file is written.
//
// A dump to send is written (or copied) into <base dir>\CrashReports\ as
// <module>_<date>-<time>_<pid>_<n>.dmp together with <same name>.dmp.fields (the form fields,
// key=value lines; written last, so it marks a complete dump). The dump and its .fields are
// deleted after an HTTP 2xx answer. What could not be sent (no network, the process died) stays
// there and is sent by the next start of the same module (CrashReport_Configure). Only this
// folder is ever touched: the dumps the original code writes next to the exe stay as they are.
//
// WinINet and dbghelp.dll are loaded at run time, so the import tables of the exes do not change.
//
// The release reported is OPENVSRO_RELEASE (a define CI sets to openvsro@vX.Y.Z; "dev" without).

// pszURL: the configured minidump URL, e.g. https://host/api/<project>/minidump/?sentry_key=<key>;
// NULL or "": the compiled-in CRASH_REPORT_URL (off when that is empty); "off" / "0": off.
// pszModule: the module name ("SR_GameServer", "sro_client"), also
// the prefix of its pending files. pszEnvironment: NULL or "" = "production". pszBaseDir: the
// folder that gets the CrashReports subfolder (the module's exe folder). Starts the background
// uploader, which first sends the dumps a previous run left behind. Call it once, at start-up.
void CrashReport_Configure(const char* pszURL, const char* pszModule, const char* pszEnvironment,
                           const char* pszBaseDir);

bool CrashReport_IsEnabled();

// The crash path (unhandled exception filters): copies the dump just written to pszDumpFile into
// the pending folder and tries to send it, waiting at most 10 seconds. Does no heap work of its
// own on the crashing thread; the upload runs on a new thread (WinINet), and what it cannot send
// is sent at the next start.
void CrashReport_SubmitCrashDump(const char* pszDumpFile);

// An unhandled exception filter of a module without a dump of its own (the launcher): writes a
// minidump of pExceptionInfo into the pending folder and sends it, waiting at most 10 seconds.
void CrashReport_SubmitException(EXCEPTION_POINTERS* pExceptionInfo);

// The assert paths: a minidump of the calling thread is written into the pending folder and sent.
// Per call site (pszFile + nLine, or pSite when pszFile is NULL) at most one report per 10
// minutes; the repeats in between are counted and sent with the next report of that site
// (suppressed_count). bWait: wait for the upload (at most 10 seconds), for asserts after which
// the process may exit; otherwise the background uploader sends it.
void CrashReport_ReportAssert(const char* pszFile, int nLine, const char* pszText, void* pSite,
                              bool bWait);
