"""Models and engines: the depth models of the SDK's catalog with their
variants (cached here or not), and the inference engines with whether this
computer can run them now. No camera, no download.

    python python/models_engines.py
"""
from depz_camera_sdk_inference import describe_engines, is_model_cached, list_models


def main() -> int:
    models = list_models()
    for m in models:
        kind = "depth" if m.outputs_depth else "disparity"
        tags = [kind, "neural" if m.neural else "classical"] + (["mono"] if m.mono else [])
        if m.default_for:
            tags.append(f"recommended for {m.default_for}")
        print(f"{m.slug} - {m.label} ({', '.join(tags)}; licence {m.licence or '-'})")
        for v in m.variants:
            size = f"{v.input_size[1]}x{v.input_size[0]}" if v.input_size else "any size"
            cached = "cached" if is_model_cached(m.slug, v.slug) else "not downloaded"
            print(f"    {v.slug:<28} {size:<10} {cached}")
    print()
    engines = describe_engines()
    for e in engines:                         # the SDK's fixed order; it recommends none
        # (r11 review: EngineInfo.available merges into one `state`; follow it when it lands)
        state = "available" if e.available else f"unavailable: {e.unavailable_reason}"
        print(f"{e.slug:<16} {e.kind:<9} {','.join(e.precisions):<10} {state}")
    print(f"{len(models)} model(s), {sum(e.available for e in engines)} of "
          f"{len(engines)} engine(s) available")
    return 0 if models else 1


if __name__ == "__main__":
    raise SystemExit(main())
