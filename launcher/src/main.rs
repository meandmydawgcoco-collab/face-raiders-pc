//! Play Face Raiders: one click to recompile your own copy of the game (the first time only), set up
//! what it needs, and start it in the patched Zakuro that sits next to this exe.
//!
//! BRING YOUR OWN GAME: nothing from the game ships with this. It asks for your own decrypted dump.

use std::io::{BufRead, BufReader, Write};
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};

const TITLE_ID: &str = "0004001000021D00";
const MSYS_GCC: &str = r"C:\msys64\ucrt64\bin";

fn main() {
    println!("Play Face Raiders  (BRING YOUR OWN GAME)");
    println!("----------------------------------------");
    if let Err(problem) = run() {
        println!();
        println!("Stopped: {problem}");
        pause();
        std::process::exit(1);
    }
}

fn run() -> Result<(), String> {
    let here = std::env::current_exe().map_err(|e| e.to_string())?.parent().unwrap().to_path_buf();
    let zakuro = here.join("zakuro.exe");
    let recomp = here.join("3dsrecomp.exe");
    for needed in [&zakuro, &recomp] {
        if !needed.exists() {
            return Err(format!("{} is missing. Keep this exe in the folder it came in.", needed.display()));
        }
    }
    let appdata = PathBuf::from(std::env::var_os("APPDATA").ok_or("APPDATA isn't set")?);

    let rom = rom_path(&appdata)?;
    println!("Your game: {}", rom.display());

    let library = appdata.join("3dsrecomp").join(format!("{TITLE_ID}.dll"));
    if library.exists() {
        println!("Already recompiled, skipping that step.");
    } else {
        recompile(&recomp, &rom)?;
        if !library.exists() {
            return Err("the recompile finished but made no Face Raiders library. Is this file Face Raiders?".into());
        }
    }

    setup(&appdata)?;

    println!("Starting the game...");
    Command::new(&zakuro).arg(&rom).current_dir(&here).spawn().map_err(|e| format!("couldn't start Zakuro, {e}"))?;
    Ok(())
}

/// the ROM dragged onto the exe, or the one picked last time, or a new pick
fn rom_path(appdata: &Path) -> Result<PathBuf, String> {
    let saved = appdata.join("face-raiders-pc").join("rom-path.txt");
    let dropped = std::env::args_os().nth(1).map(PathBuf::from).filter(|path| path.is_file());
    let remembered = std::fs::read_to_string(&saved).ok().map(|text| PathBuf::from(text.trim())).filter(|path| path.is_file());
    let rom = match dropped.or(remembered) {
        Some(rom) => rom,
        None => {
            println!("Pick your DECRYPTED Face Raiders, dumped from your own 3DS...");
            rfd::FileDialog::new()
                .set_title("Pick your decrypted Face Raiders (.cia, .3ds, .cci or .cxi)")
                .add_filter("3DS game", &["cia", "3ds", "cci", "cxi"])
                .pick_file()
                .ok_or("no game was picked")?
        }
    };
    let _ = std::fs::create_dir_all(saved.parent().unwrap());
    let _ = std::fs::write(&saved, rom.to_string_lossy().as_bytes());
    Ok(rom)
}

/// recompiles the game with the bundled 3dsrecomp, finding or installing gcc first
fn recompile(recomp: &Path, rom: &Path) -> Result<(), String> {
    println!();
    println!("First time: recompiling your game. This takes about 5 to 10 minutes, once.");
    let gcc_dir = find_gcc().or_else(install_gcc)?;
    let mut path = std::ffi::OsString::new();
    if let Some(dir) = &gcc_dir {
        path.push(dir);
        path.push(";");
    }
    path.push(std::env::var_os("PATH").unwrap_or_default());

    let mut child = Command::new(recomp)
        .arg("build")
        .arg(rom)
        .env("PATH", path)
        .stdout(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()
        .map_err(|e| format!("couldn't start 3dsrecomp, {e}"))?;
    // both streams shown as they come, stderr kept to explain a failure
    let out = child.stdout.take().unwrap();
    let echo = std::thread::spawn(move || {
        for line in BufReader::new(out).lines().map_while(Result::ok) {
            println!("  {line}");
        }
    });
    let mut said = String::new();
    for line in BufReader::new(child.stderr.take().unwrap()).lines().map_while(Result::ok) {
        println!("  {line}");
        said.push_str(&line);
        said.push('\n');
    }
    let _ = echo.join();
    let status = child.wait().map_err(|e| e.to_string())?;
    if status.success() {
        return Ok(());
    }
    if said.to_lowercase().contains("encrypted") {
        return Err("your game file is encrypted. Dump a DECRYPTED copy from your 3DS (GUIDE.md, Phase 3), then drag it onto this exe.".into());
    }
    Err("the recompile failed. The messages above say why.".into())
}

/// a folder to put on PATH for gcc, None when it's on PATH already
fn find_gcc() -> Result<Option<PathBuf>, ()> {
    let runs = |gcc: &Path| Command::new(gcc).arg("--version").stdout(Stdio::null()).stderr(Stdio::null()).status().is_ok_and(|s| s.success());
    if runs(Path::new("gcc")) {
        return Ok(None);
    }
    let msys = PathBuf::from(MSYS_GCC);
    if runs(&msys.join("gcc.exe")) {
        return Ok(Some(msys));
    }
    Err(())
}

/// installs MSYS2 and its gcc with winget, after asking
fn install_gcc(_: ()) -> Result<Option<PathBuf>, String> {
    println!();
    println!("Recompiling needs a free C compiler (gcc, from MSYS2), and it isn't installed.");
    print!("Install it now with winget? It's about 500 MB. [Y/n] ");
    let _ = std::io::stdout().flush();
    let mut answer = String::new();
    let _ = std::io::stdin().read_line(&mut answer);
    if answer.trim().to_lowercase().starts_with('n') {
        return Err("gcc is needed to recompile. Install it as GUIDE.md Phase 1 says, then run this again.".into());
    }
    let msys_root = Path::new(r"C:\msys64");
    if !msys_root.join(r"usr\bin\bash.exe").exists() {
        println!("Installing MSYS2...");
        let status = Command::new("winget")
            .args(["install", "--id", "MSYS2.MSYS2", "-e", "--accept-package-agreements", "--accept-source-agreements"])
            .status()
            .map_err(|e| format!("couldn't run winget, {e}"))?;
        if !status.success() && !msys_root.join(r"usr\bin\bash.exe").exists() {
            return Err("MSYS2 didn't install. Install it as GUIDE.md Phase 1 says, then run this again.".into());
        }
    }
    println!("Installing gcc (the first start of MSYS2 takes a minute)...");
    let status = Command::new(msys_root.join(r"usr\bin\bash.exe"))
        .args(["-lc", "pacman -S --noconfirm --needed mingw-w64-ucrt-x86_64-gcc"])
        .env("MSYSTEM", "UCRT64")
        .status()
        .map_err(|e| format!("couldn't start MSYS2, {e}"))?;
    if !status.success() {
        return Err("installing gcc failed. Open MSYS2 UCRT64 and follow GUIDE.md Phase 1.3, then run this again.".into());
    }
    find_gcc().map_err(|()| "gcc still isn't there after installing. Follow GUIDE.md Phase 1.3.".to_string())
}

/// what a real 3DS already has and Face Raiders' own settings, left alone when they're there
fn setup(appdata: &Path) -> Result<(), String> {
    let data = appdata.join("zakuro");
    let shared = data.join(r"user\extdata\shared");
    std::fs::create_dir_all(shared.join("00000000F0000001")).map_err(|e| e.to_string())?;
    let format = shared.join("00000000F0000001.format");
    if !format.exists() {
        std::fs::write(&format, [0u8; 16]).map_err(|e| e.to_string())?;
        println!("Created the shared save data Face Raiders needs.");
    }

    let settings = data.join("settings.toml");
    let section = format!("[per_game.{TITLE_ID}]");
    let mut text = std::fs::read_to_string(&settings).unwrap_or_default();
    if !text.contains(&section) {
        if zakuro_running() {
            println!("Zakuro is open, so Face Raiders' settings weren't added. Close it and run this again for them.");
            return Ok(());
        }
        if !text.is_empty() && !text.ends_with('\n') {
            text.push('\n');
        }
        text.push_str(&format!("\n{section}\nresolution = 5\nlayout = \"top_only\"\ntop_shape = \"wide16x9\"\n"));
        std::fs::write(&settings, text).map_err(|e| e.to_string())?;
        println!("Face Raiders set to: top screen only, 16:9 widescreen, 5x resolution.");
    }
    Ok(())
}

fn zakuro_running() -> bool {
    Command::new("tasklist")
        .args(["/FI", "IMAGENAME eq zakuro.exe", "/NH"])
        .output()
        .is_ok_and(|out| String::from_utf8_lossy(&out.stdout).to_lowercase().contains("zakuro.exe"))
}

fn pause() {
    print!("Press Enter to close.");
    let _ = std::io::stdout().flush();
    let _ = std::io::stdin().read_line(&mut String::new());
}
