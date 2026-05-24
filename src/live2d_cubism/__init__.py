from .model3 import (
    ExpressionDefinition,
    FileReferences,
    GroupDefinition,
    HitAreaDefinition,
    Model3Definition,
    MotionDefinition,
)
from .assets import MissingAssetError, ResolvedModelAssets
from .blueprint import ModelBlueprint, MotionGroupBlueprint
from .demo import DemoReport, FeatureCheck, FullFeatureDemoResult, build_demo_report, run_full_feature_demo

_NATIVE_IMPORT_ERROR = None

try:
    from ._live2d_cubism_native import LogLevel, Model, Runtime
except ImportError as exc:  # pragma: no cover - exercised only without native build
    _NATIVE_IMPORT_ERROR = exc

    class LogLevel:  # type: ignore[no-redef]
        VERBOSE = 0
        DEBUG = 1
        INFO = 2
        WARNING = 3
        ERROR = 4
        OFF = 5

    class Runtime:  # type: ignore[no-redef]
        def __init__(self, *args, **kwargs):
            raise ImportError(
                "The native extension is not available. Build the package with scikit-build-core "
                "after preparing the Cubism OpenGL dependencies."
            ) from _NATIVE_IMPORT_ERROR

    class Model:  # type: ignore[no-redef]
        def __init__(self, *args, **kwargs):
            raise ImportError(
                "The native extension is not available. Build the package with scikit-build-core "
                "after preparing the Cubism OpenGL dependencies."
            ) from _NATIVE_IMPORT_ERROR


def native_available() -> bool:
    return _NATIVE_IMPORT_ERROR is None


__all__ = [
    "ExpressionDefinition",
    "FileReferences",
    "GroupDefinition",
    "HitAreaDefinition",
    "LogLevel",
    "MissingAssetError",
    "Model",
    "DemoReport",
    "FeatureCheck",
    "FullFeatureDemoResult",
    "Model3Definition",
    "MotionDefinition",
    "MotionGroupBlueprint",
    "ResolvedModelAssets",
    "Runtime",
    "ModelBlueprint",
    "build_demo_report",
    "run_full_feature_demo",
    "native_available",
]
