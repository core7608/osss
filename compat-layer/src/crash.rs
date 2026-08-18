// Aura OS — aura-exec: .aura-crash records. GPL-3.0-or-later.
//
// Aura OS never leaves raw core dumps in user-visible places. A Windows app
// that dies abnormally produces one JSON record with the .aura-crash
// extension in the compat layer's crash directory — the same schema as
// aura-init's records (docs/ARCHITECTURE.md §7).

use std::fs;
use std::io::Write;
use std::path::Path;
use std::time::{SystemTime, UNIX_EPOCH};

use crate::config::crash_dir;

pub struct CrashInfo<'a> {
    pub name: &'a str,
    pub file: &'a str,
    pub exit_status: Option<i32>,
    pub signal: Option<i32>,
    pub message: &'a str,
}

/// Write one .aura-crash record. Returns its path on success.
pub fn record(root: &Path, info: &CrashInfo) -> Option<std::path::PathBuf> {
    let dir = crash_dir(root);
    if fs::create_dir_all(&dir).is_err() {
        return None;
    }
    let ts = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_secs())
        .unwrap_or(0);
    let safe = info
        .name
        .chars()
        .map(|c| if c.is_ascii_alphanumeric() { c } else { '_' })
        .collect::<String>();
    let path = dir.join(format!("{}-{}.aura-crash", safe, ts));

    let mut f = match fs::File::create(&path) {
        Ok(f) => f,
        Err(_) => return None,
    };
    let json_escape = |s: &str| {
        s.replace('\\', "\\\\")
            .replace('"', "\\\"")
            .replace('\n', "\\n")
    };
    let _ = writeln!(f, "{{");
    let _ = writeln!(f, "  \"format\": \"aura-crash-1\",");
    let _ = writeln!(f, "  \"name\": \"{}\",", json_escape(info.name));
    let _ = writeln!(f, "  \"kind\": \"wine-app\",");
    let _ = writeln!(f, "  \"file\": \"{}\",", json_escape(info.file));
    if let Some(code) = info.exit_status {
        let _ = writeln!(f, "  \"exit_status\": {},", code);
    } else {
        let _ = writeln!(f, "  \"exit_status\": null,");
    }
    if let Some(sig) = info.signal {
        let _ = writeln!(f, "  \"signal\": {},", sig);
    } else {
        let _ = writeln!(f, "  \"signal\": null,");
    }
    let _ = writeln!(f, "  \"message\": \"{}\",", json_escape(info.message));
    let _ = writeln!(f, "  \"timestamp\": {}", ts);
    let _ = writeln!(f, "}}");
    Some(path)
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn writes_roundtrip() {
        let dir = std::env::temp_dir().join(format!("aura-crash-test-{}", std::process::id()));
        let _ = fs::remove_dir_all(&dir);
        let path = record(
            &dir,
            &CrashInfo {
                name: "Test \"App\"",
                file: "/tmp/x.exe",
                exit_status: Some(5),
                signal: None,
                message: "The application quit unexpectedly.",
            },
        );
        assert!(path.is_some());
        let content = fs::read_to_string(path.unwrap()).unwrap();
        assert!(content.contains("\"format\": \"aura-crash-1\""));
        assert!(content.contains("Test \\\"App\\\""));
        assert!(content.contains("\"exit_status\": 5"));
        let _ = fs::remove_dir_all(&dir);
    }
}
