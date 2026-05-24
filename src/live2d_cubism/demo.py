from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Any

from .blueprint import ModelBlueprint


@dataclass(frozen=True, slots=True)
class FeatureCheck:
    name: str
    supported_now: bool
    detail: str


@dataclass(frozen=True, slots=True)
class DemoReport:
    manifest_path: Path
    native_ready: bool
    feature_checks: tuple[FeatureCheck, ...]

    @property
    def supported_count(self) -> int:
        return sum(1 for check in self.feature_checks if check.supported_now)

    @property
    def total_count(self) -> int:
        return len(self.feature_checks)


@dataclass(frozen=True, slots=True)
class FullFeatureDemoResult:
    manifest_path: Path
    success: bool
    details: dict[str, Any]


def _run_full_feature_sequence(model: Any, frames: int) -> dict[str, Any]:
    details: dict[str, Any] = {
        "expression_started": False,
        "motion_started": False,
        "callbacks_enabled": False,
        "renderer_api_coverage": False,
    }

    callbacks: dict[str, list[str]] = {
        "began": [],
        "finished": [],
        "events": [],
    }

    if hasattr(model, "set_motion_began_callback") and hasattr(model, "set_motion_finished_callback") and hasattr(model, "set_motion_event_callback"):
        model.set_motion_began_callback(callbacks["began"].append)
        model.set_motion_finished_callback(callbacks["finished"].append)
        model.set_motion_event_callback(callbacks["events"].append)
        details["callbacks_enabled"] = True

    if hasattr(model, "set_dragging"):
        model.set_dragging(0.15, -0.2)

    if hasattr(model, "set_acceleration"):
        model.set_acceleration(0.05, 0.1, 0.2)

    expression_names = model.expression_names() if hasattr(model, "expression_names") else []
    if expression_names and hasattr(model, "set_expression"):
        details["expression_started"] = bool(model.set_expression(expression_names[0]))

    motion_groups = model.motion_group_names() if hasattr(model, "motion_group_names") else []
    if motion_groups and hasattr(model, "start_motion"):
        details["motion_started"] = bool(model.start_motion(motion_groups[0], 0))

    update_frames = max(1, frames)
    for _ in range(update_frames):
        model.update(1.0 / 60.0)

    details["renderer_api_coverage"] = all(
        hasattr(model, name)
        for name in (
            "create_renderer",
            "draw",
            "set_model_color",
            "set_renderer_culling",
            "set_renderer_anisotropy",
            "copy_offscreen_color_buffer",
            "copy_current_offscreen_color_buffer",
            "current_offscreen_index",
        )
    )
    details["callback_counts"] = {key: len(value) for key, value in callbacks.items()}
    details["motions_finished"] = bool(model.motions_finished) if hasattr(model, "motions_finished") else False
    details["expressions_finished"] = bool(model.expressions_finished) if hasattr(model, "expressions_finished") else False

    return details


def run_full_feature_demo(path: str | Path, *, frames: int = 180) -> FullFeatureDemoResult:
    blueprint = ModelBlueprint.from_file(path)
    from . import Model, Runtime, native_available

    if not native_available():
        return FullFeatureDemoResult(
            manifest_path=blueprint.manifest_path,
            success=False,
            details={"error": "Native extension is unavailable."},
        )

    runtime = Runtime()
    model = None
    try:
        model = Model(str(blueprint.manifest_path))
        details = _run_full_feature_sequence(model, frames=frames)
        success = bool(details.get("renderer_api_coverage"))
        return FullFeatureDemoResult(
            manifest_path=blueprint.manifest_path,
            success=success,
            details=details,
        )
    except Exception as exc:
        return FullFeatureDemoResult(
            manifest_path=blueprint.manifest_path,
            success=False,
            details={"error": f"{type(exc).__name__}: {exc}"},
        )
    finally:
        if model is not None:
            del model
        runtime.shutdown()


def build_demo_report(path: str | Path) -> DemoReport:
    blueprint = ModelBlueprint.from_file(path)
    from . import Model, Runtime, native_available

    native_ready = native_available()
    motion_runtime_ready = native_ready and hasattr(Model, "start_motion")
    expression_runtime_ready = native_ready and hasattr(Model, "set_expression")
    motion_callback_ready = native_ready and hasattr(Model, "set_motion_event_callback")
    physics_runtime_ready = False
    pose_runtime_ready = False
    look_runtime_ready = native_ready and hasattr(Model, "set_dragging")
    renderer_runtime_ready = (
        native_ready
        and hasattr(Model, "create_renderer")
        and hasattr(Model, "draw")
        and hasattr(Model, "drawable_masks")
        and hasattr(Model, "set_render_target_size")
        and hasattr(Model, "copy_offscreen_color_buffer")
        and hasattr(Model, "current_offscreen_index")
        and hasattr(Model, "set_model_color")
    )
    full_feature_demo_ready = False

    if native_ready:
        runtime = Runtime()
        model = Model(str(blueprint.manifest_path))
        physics_runtime_ready = bool(getattr(model, "has_physics", False)) and hasattr(model, "update")
        pose_runtime_ready = bool(getattr(model, "has_pose", False)) and hasattr(model, "update")
        del model
        runtime.shutdown()

        demo_result = run_full_feature_demo(blueprint.manifest_path, frames=90)
        full_feature_demo_ready = demo_result.success

    feature_checks = (
        FeatureCheck("manifest-parse", True, "model3.json parser is available."),
        FeatureCheck("asset-resolution", True, "ResolvedModelAssets validates file layout."),
        FeatureCheck("native-runtime", native_ready, "Native Runtime requires a successful local build."),
        FeatureCheck("native-model-load", native_ready, "Native Model requires the extension module."),
        FeatureCheck("parameter-api", native_ready, "Parameter read/write is exposed through the native Model."),
        FeatureCheck("part-api", native_ready, "Part opacity and identifiers are exposed through the native Model."),
        FeatureCheck("drawable-api", native_ready, "Drawable identifiers and counts are exposed through the native Model."),
        FeatureCheck("motion-metadata", True, "Motion groups are visible through Blueprint metadata."),
        FeatureCheck("expression-metadata", True, "Expression metadata is visible through Blueprint metadata."),
        FeatureCheck("motion-runtime", motion_runtime_ready, "Basic motion playback entrypoints are available through the native Model."),
        FeatureCheck("expression-runtime", expression_runtime_ready, "Basic expression playback entrypoints are available through the native Model."),
        FeatureCheck("motion-callback-bridge", motion_callback_ready, "Motion began / finished / user-data callbacks can be bridged into Python."),
        FeatureCheck("physics-runtime", physics_runtime_ready, "Physics update orchestration is available for models that ship physics assets."),
        FeatureCheck("pose-runtime", pose_runtime_ready, "Pose orchestration is available for models that ship pose assets."),
        FeatureCheck("look-at-runtime", look_runtime_ready, "Look-at and dragging controls are available through the native Model."),
        FeatureCheck("renderer-runtime", renderer_runtime_ready, "OpenGL renderer entrypoints are available through the native Model."),
        FeatureCheck("full-feature-demo", full_feature_demo_ready, "Runnable full-feature smoke demo is available for model runtime, motion/expression, callbacks, and renderer API coverage."),
    )

    return DemoReport(
        manifest_path=blueprint.manifest_path,
        native_ready=native_ready,
        feature_checks=feature_checks,
    )
