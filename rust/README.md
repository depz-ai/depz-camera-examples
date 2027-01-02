# Rust example

One program so far, SLAM, over the crates
[`depz-camera-sdk`](https://crates.io/crates/depz-camera-sdk) and
[`depz-camera-sdk-slam`](https://crates.io/crates/depz-camera-sdk-slam). They do not carry the
native libraries: take the two archives of the
[SDK's release](https://github.com/depz-ai/depz-camera-sdk/releases/tag/v0.9.10) for your platform
and unpack them into one folder (Linux x86-64 here):

```bash
mkdir sdk
tar -xzf depz-sdk-native-0.9.10-linux-x86_64.tar.gz -C sdk --strip-components 1
tar -xzf depz-slam-native-0.9.10-linux-x86_64.tar.gz -C sdk --strip-components 1
export DEPZ_LIB_DIR="$PWD/sdk/lib" LD_LIBRARY_PATH="$PWD/sdk/lib"     # macOS: DYLD_LIBRARY_PATH
cargo run --manifest-path rust/Cargo.toml --bin slam_walk                    # the sample recording
cargo run --manifest-path rust/Cargo.toml --bin slam_walk -- --camera --save home.map
```

| Program | Arguments |
|---|---|
| `slam_walk` | `[--camera [SERIAL]] [--recording PATH] [--seconds N] [--map PATH] [--save PATH]` |

It prints what the SLAM example of the other languages prints: see [python/](../python/#slam).
The crates, the SDK's libraries and the SLAM library are of exactly the same version.
