from __future__ import annotations

import argparse
import json
from pathlib import Path
import sys


PROJECT_ROOT = Path(__file__).resolve().parents[1]
SRC_ROOT = PROJECT_ROOT / "src"
DEFAULT_MODEL3_PATH = PROJECT_ROOT / "demo" / "resources" / "椿" / "椿.model3.json"
if not DEFAULT_MODEL3_PATH.exists():
    DEFAULT_MODEL3_PATH = PROJECT_ROOT.parent.parent / "Samples" / "Resources" / "Hiyori" / "Hiyori.model3.json"

try:
    from live2d_cubism.demo import build_demo_report, run_full_feature_demo  # type: ignore[attr-defined]  # noqa: E402
except ImportError:
    if str(SRC_ROOT) not in sys.path:
        sys.path.insert(0, str(SRC_ROOT))

    from live2d_cubism.demo import build_demo_report, run_full_feature_demo  # noqa: E402


def main() -> int:
    parser = argparse.ArgumentParser(description="Feature-oriented demo harness for the Live2D Python wrapper scaffold.")
    parser.add_argument(
        "model3_path",
        nargs="?",
        default=str(DEFAULT_MODEL3_PATH),
        help="Path to a model3.json file.",
    )
    parser.add_argument(
        "--run-full-demo",
        action="store_true",
        help="Run the full-feature smoke demo sequence in addition to printing the feature matrix.",
    )
    parser.add_argument(
        "--frames",
        type=int,
        default=180,
        help="Frame count for the full-feature smoke demo sequence.",
    )
    args = parser.parse_args()

    report = build_demo_report(args.model3_path)

    print(f"Manifest: {report.manifest_path}")
    print(f"Native ready: {report.native_ready}")
    print(f"Supported checks: {report.supported_count}/{report.total_count}")
    print()

    for check in report.feature_checks:
        status = "OK" if check.supported_now else "TODO"
        print(f"[{status}] {check.name}: {check.detail}")

    if args.run_full_demo:
        full_demo = run_full_feature_demo(args.model3_path, frames=args.frames)
        print()
        print("Full demo result:")
        print(f"Success: {full_demo.success}")
        print(json.dumps(full_demo.details, indent=2, ensure_ascii=False))

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
