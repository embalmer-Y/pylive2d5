from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path

from .assets import ResolvedModelAssets
from .model3 import ExpressionDefinition, Model3Definition, MotionDefinition


@dataclass(frozen=True, slots=True)
class MotionGroupBlueprint:
    name: str
    motions: tuple[MotionDefinition, ...]


@dataclass(frozen=True, slots=True)
class ModelBlueprint:
    definition: Model3Definition
    assets: ResolvedModelAssets

    @classmethod
    def from_file(cls, path: str | Path, *, require_existing: bool = True) -> "ModelBlueprint":
        definition = Model3Definition.from_file(path)
        assets = ResolvedModelAssets.from_definition(definition, require_existing=require_existing)
        return cls(definition=definition, assets=assets)

    @property
    def manifest_path(self) -> Path:
        return self.definition.source_path

    @property
    def root_directory(self) -> Path:
        return self.definition.root_directory

    @property
    def expression_names(self) -> tuple[str, ...]:
        return self.definition.expression_names

    @property
    def motion_group_names(self) -> tuple[str, ...]:
        return self.definition.motion_group_names

    def expression_definitions(self) -> tuple[ExpressionDefinition, ...]:
        return self.definition.file_references.expressions

    def motion_groups(self) -> tuple[MotionGroupBlueprint, ...]:
        return tuple(
            MotionGroupBlueprint(name=group_name, motions=motions)
            for group_name, motions in self.definition.file_references.motions.items()
        )

    def create_native_model(self):
        from . import Model

        return Model(str(self.manifest_path))
