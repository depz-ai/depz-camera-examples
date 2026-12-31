//! SLAM: where the camera is, the path it took and a map of the place. Prints the camera's
//! position and how many pictures were left out.
//!
//!     cargo run --bin slam_walk -- [--camera [SERIAL]] [--recording PATH] [--seconds N] [--map PATH] [--save PATH]
//!
//! On a computer that is too slow for the camera SLAM leaves pictures out, and the path suffers
//! from it. A live walk therefore prints the share of the last 5 seconds. What helps: a lower
//! frame rate, closing other programs. A recording is read frame by frame here, so nothing is
//! left out, however slow the computer.
//!
//! --map goes on in a saved map. Prints "<n> pose(s)" last and fails when it got none.

use std::collections::VecDeque;
use std::path::Path;
use std::process::ExitCode;
use std::time::{Duration, Instant};

use depz_camera_sdk::*;
use depz_camera_sdk_slam::*;

const SAMPLE: &str = concat!(env!("CARGO_MANIFEST_DIR"), "/../data/sample_stereo.mkv");
const USAGE: &str = "usage: slam_walk [--camera [SERIAL]] [--recording PATH] [--seconds N] [--map PATH] [--save PATH]";

struct Args {
    camera: Option<String>, // "": the first usable one
    recording: String,
    seconds: f64,
    map: Option<String>,
    save: Option<String>,
}

fn parse() -> Option<Args> {
    let mut a = Args { camera: None, recording: SAMPLE.into(), seconds: 30.0, map: None, save: None };
    let mut it = std::env::args().skip(1).peekable();
    while let Some(k) = it.next() {
        match k.as_str() {
            "--camera" => a.camera = Some(it.next_if(|v| !v.starts_with('-')).unwrap_or_default()),
            "--recording" => a.recording = it.next()?,
            "--seconds" => a.seconds = it.next()?.parse().ok()?,
            "--map" => a.map = Some(it.next()?),
            "--save" => a.save = Some(it.next()?),
            _ => return None,
        }
    }
    Some(a)
}

/// `camera_from_world` takes a point of the world into the camera's axes, so the camera is at
/// -R^T t: x right, y down, z forward.
fn tell(s: &SlamStatus, skipped: i64, total: i64) {
    let m = &s.camera_from_world;
    let at = |k: usize| -(m[k] * m[3] + m[4 + k] * m[7] + m[8 + k] * m[11]);
    println!(
        "{:?}: x {:.2} y {:.2} z {:.2} m, left out {skipped} of the last {total} pictures",
        s.state,
        at(0),
        at(1),
        at(2)
    );
}

/// The source hands its frames over by itself; ask for the status as often as you like.
fn walk_live(slam: &SlamSession, seconds: f64) -> Result<()> {
    let mut counts = VecDeque::new(); // (taken, skipped) every half second
    let start = Instant::now();
    while start.elapsed().as_secs_f64() < seconds {
        std::thread::sleep(Duration::from_millis(500));
        let s = slam.status()?;
        if s.state == SlamState::Failed {
            break;
        }
        counts.push_back((s.frames_taken, s.frames_skipped));
        if counts.len() > 11 {
            counts.pop_front(); // 5 seconds
        }
        let (taken, before) = counts[0];
        let skipped = s.frames_skipped - before;
        tell(&s, skipped, s.frames_taken - taken + skipped);
    }
    Ok(())
}

fn walk(a: &Args) -> Result<usize> {
    let options = SlamOptions { map_path: a.map.as_deref().map(Path::new), ..SlamOptions::default() };
    let slam;
    if let Some(serial) = &a.camera {
        let camera = find_camera(Some(serial.as_str()).filter(|s| !s.is_empty()))?;
        let mut source = CameraSource::new(&camera, None, None)?;
        source.set_initial_controls(&exposure_low_blur())?; // a camera that moves wants short exposures
        slam = SlamSession::with_options(&source, &options)?;
        source.open()?;
        walk_live(&slam, a.seconds)?;
        slam.stop()?; // the path and the map stay readable
    } else {
        let mut source = MkvSource::new(&a.recording, ReplayMode::EveryFrame, false, false)?;
        slam = SlamSession::with_options(&source, &options)?;
        source.open()?;
        let mut n = 0;
        while let Some(raw) = source.grab(None)? {
            slam.feed(&raw)?;
            n += 1;
            if n % 10 == 0 {
                let s = slam.status()?;
                tell(&s, s.frames_skipped, s.frames_taken + s.frames_skipped);
            }
        }
        slam.stop()?;
    }
    if let Some(error) = slam.error() {
        return Err(error); // what ended the walk by itself
    }
    let s = slam.status()?;
    if let Some(path) = &a.save {
        slam.save_map(path)?;
        println!("map saved: {path}");
    }
    println!(
        "{} map point(s), left out {} of {} pictures",
        s.map_points_count,
        s.frames_skipped,
        s.frames_taken + s.frames_skipped
    );
    Ok(s.path_count)
}

fn main() -> ExitCode {
    let Some(args) = parse() else {
        eprintln!("{USAGE}");
        return ExitCode::from(2);
    };
    let poses = walk(&args).unwrap_or_else(|e| {
        eprintln!("failed: {} ({})", e.code.as_str(), e.message);
        0
    });
    println!("{poses} pose(s)");
    if poses > 0 { ExitCode::SUCCESS } else { ExitCode::FAILURE }
}
