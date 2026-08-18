// Aura OS — aura-exec: entry point. GPL-3.0-or-later.
//
// The single, silent execution path for Windows files on Aura OS:
//
//   aura-exec [flags] FILE [ARGS...]
//
//   --profile ID   use a specific compatibility profile
//   --yes          approve a quarantined file (App Guard)
//   --install      register .exe/.msi/.bat file associations (install mode)
//   --info         show the compat layer layout and profiles
//
// Policy:
//   * Only .exe/.msi/.bat are accepted; native ELF binaries are refused
//     outright — Aura OS exposes no other execution path from the UI.
//   * Wine runs silently (WINEDEBUG=-all, no Gecko/Mono, no dialogs); only
//     the target application's own window ever appears.
//   * Everything lives under /usr/lib/aura/.compat/ (hidden, non-standard).
//   * Quarantined files require approval; abnormal deaths produce
//     .aura-crash records.

mod config;
mod crash;
mod launcher;
mod prefix;
mod profile;
mod quarantine;

use std::fs;
use std::path::{Path, PathBuf};
use std::process::exit;

use config::{compat_root, FileKind};
use crash::CrashInfo;

struct Options {
    file: PathBuf,
    pass_args: Vec<String>,
    profile: Option<String>,
    yes: bool,
    install: bool,
    info: bool,
}

fn usage(prog: &str) -> ! {
    eprintln!(
        "aura-exec {} — Aura OS silent launcher for Windows applications\n\
         \n\
         usage: {} [--profile ID] [--yes] FILE [ARGS...]\n\
                {} --install       register .exe/.msi/.bat associations\n\
                {} --info          show compatibility layer information\n",
        env!("CARGO_PKG_VERSION"),
        prog,
        prog,
        prog
    );
    exit(2);
}

fn parse_args() -> Options {
    let args: Vec<String> = std::env::args().collect();
    let prog = args.first().cloned().unwrap_or_else(|| "aura-exec".into());
    let mut opts = Options {
        file: PathBuf::new(),
        pass_args: Vec::new(),
        profile: None,
        yes: false,
        install: false,
        info: false,
    };
    let mut i = 1;
    let mut seen_file = false;
    while i < args.len() {
        let a = &args[i];
        if !seen_file {
            match a.as_str() {
                "--help" | "-h" => usage(&prog),
                "--version" => {
                    println!("aura-exec {} (Aura OS)", env!("CARGO_PKG_VERSION"));
                    exit(0);
                }
                "--install" => opts.install = true,
                "--info" => opts.info = true,
                "--yes" => opts.yes = true,
                "--profile" => {
                    i += 1;
                    opts.profile = Some(args.get(i).cloned().unwrap_or_default());
                }
                _ if a.starts_with("--profile=") => {
                    opts.profile = Some(a["--profile=".len()..].to_string());
                }
                _ => {
                    opts.file = PathBuf::from(a);
                    seen_file = true;
                }
            }
        } else {
            opts.pass_args.push(a.clone());
        }
        i += 1;
    }
    if !opts.install && !opts.info && opts.file.as_os_str().is_empty() {
        usage(&prog);
    }
    opts
}

fn info() -> i32 {
    let root = compat_root();
    println!("Aura OS compatibility layer");
    println!("  root: {}", root.display());
    println!("  wine runtimes:  {}", config::runtimes_dir(&root).display());
    println!("  app prefixes:   {}", config::prefixes_dir(&root).display());
    println!("  profiles:       {}", config::profiles_dir(&root).display());
    println!("  catalog:        {}", config::catalog_dir(&root).display());
    println!("  crash records:  {}", config::crash_dir(&root).display());
    match profile::Profile::load_all(&root) {
        Ok(profiles) if !profiles.is_empty() => {
            println!("\ncompatibility profiles:");
            for p in &profiles {
                println!(
                    "  {:<20} {} (Windows {}, DXVK {}, VKD3D {}, sandbox {})",
                    p.id, p.name, p.windows_version,
                    if p.dxvk { "on" } else { "off" },
                    if p.vkd3d { "on" } else { "off" },
                    p.sandbox
                );
            }
        }
        _ => println!("\n(no compatibility profiles installed)"),
    }
    0
}

fn install_associations() -> i32 {
    // Delegate to the install-time script shipped next to the compat layer.
    let script = Path::new("/usr/lib/aura/scripts/install-associations.sh");
    if script.exists() {
        let status = std::process::Command::new("sh")
            .arg(script)
            .status();
        return match status {
            Ok(s) if s.success() => 0,
            _ => 1,
        };
    }
    eprintln!(
        "aura-exec: association installer not found at {} — \
         run it from the compat-layer build tree during installation",
        script.display()
    );
    1
}

fn refuse_elf(path: &Path) -> bool {
    use std::io::Read;
    let mut f = match fs::File::open(path) {
        Ok(f) => f,
        Err(_) => return false,
    };
    let mut magic = [0u8; 4];
    if f.read_exact(&mut magic).is_err() {
        return false;
    }
    &magic == b"\x7fELF"
}

fn run(opts: &Options) -> i32 {
    let root = compat_root();
    let file = &opts.file;

    if !file.exists() {
        eprintln!("aura-exec: no such file: {}", file.display());
        return 1;
    }
    let kind = match FileKind::from_path(file) {
        Some(k) => k,
        None => {
            eprintln!(
                "aura-exec: '{}' is not a Windows application. \
                 Aura OS opens Windows apps (.exe, .msi, .bat).",
                file.display()
            );
            return 126;
        }
    };
    if refuse_elf(file) {
        eprintln!(
            "aura-exec: '{}' is a native system binary. \
             Aura OS opens Windows applications through this path only.",
            file.display()
        );
        return 126;
    }

    let name = file
        .file_name()
        .and_then(|s| s.to_str())
        .unwrap_or("Windows application");

    // App Guard: quarantine check before anything runs.
    if let Err(msg) = quarantine::check(&root, file, opts.yes, name) {
        eprintln!("aura-exec: {} — not opened.", msg);
        return 126;
    }

    // Compatibility profile resolution.
    let app_id = prefix::app_id_for(file);
    let profile = if let Some(id) = &opts.profile {
        profile::Profile::by_id(&root, id)
    } else if let Some(rec) = prefix::read_app_record(&root, &app_id) {
        profile::Profile::by_id(&root, &rec.profile)
    } else {
        profile::Profile::default_for(&root, kind)
    };
    let profile = match profile {
        Ok(p) => p,
        Err(e) => {
            eprintln!("aura-exec: {}", e);
            return 1;
        }
    };

    // Prefix (created + configured silently on first run).
    let prefix = match prefix::ensure(&root, &profile, &app_id, file, kind) {
        Ok(p) => p,
        Err(e) => {
            eprintln!("aura-exec: {}", e);
            return 1;
        }
    };

    // Build the launch plan and exec — aura-exec becomes the app.
    let plan = match launcher::plan(&root, &profile, kind, file, &prefix, &opts.pass_args) {
        Ok(p) => p,
        Err(e) => {
            eprintln!("aura-exec: {}", e);
            return 1;
        }
    };

    use std::os::unix::process::CommandExt;
    let mut cmd = std::process::Command::new(&plan.argv[0]);
    cmd.args(&plan.argv[1..]);
    for (k, v) in &plan.env {
        cmd.env(k, v);
    }
    // Deterministic Wine environment: never inherit a caller TMPDIR (some
    // Wine builds crash on it); the app's own temp space lives inside its
    // sandboxed prefix. XDG_RUNTIME_DIR is preserved — the app's Wayland
    // connection to the compositor travels through it.
    cmd.env_remove("TMPDIR");
    let err = cmd.exec();

    // exec only returns on failure — record it the Aura way.
    let _ = crash::record(
        &root,
        &CrashInfo {
            name,
            file: &file.to_string_lossy(),
            exit_status: None,
            signal: None,
            message: "The application could not be started (compatibility layer unavailable).",
        },
    );
    eprintln!(
        "aura-exec: could not start {}: {}",
        name, err
    );
    1
}

fn main() {
    let opts = parse_args();
    let code = if opts.install {
        install_associations()
    } else if opts.info {
        info()
    } else {
        run(&opts)
    };
    exit(code);
}
