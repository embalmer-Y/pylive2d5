from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path

from .model3 import Model3Definition


class MissingAssetError(FileNotFoundError):
    def __init__(self, missing_paths: tuple[Path, ...]) -> None:
        self.missing_paths = missing_paths
        message = "Missing Live2D model assets: " + ", ".join(str(path) for path in missing_paths)
        super().__init__(message)


@dataclass(frozen=True, slots=True)
class ResolvedModelAssets:
    definition: Model3Definition
    moc: Path
    textures: tuple[Path, ...]
    physics: Path | None
    pose: Path | None
    user_data: Path | None
    display_info: Path | None
    expressions: dict[str, Path]
    motions: dict[str, tuple[Path, ...]]
    sounds: dict[str, tuple[Path, ...]]

    @classmethod
    def from_definition(
        cls,
        definition: Model3Definition,
        *,
        require_existing: bool = True,
    ) -> "ResolvedModelAssets":
        expressions = {
            expression.name: definition.resolve_relative_path(expression.file)
            for expression in definition.file_references.expressions
        }
        motions = {
            group_name: tuple(definition.resolve_relative_path(motion.file) for motion in group_motions)
            for group_name, group_motions in definition.file_references.motions.items()
        }
        sounds = {
            group_name: tuple(
                definition.resolve_relative_path(motion.sound)
                for motion in group_motions
                if motion.sound is not None
            )
            for group_name, group_motions in definition.file_references.motions.items()
        }

        instance = cls(
            definition=definition,
            moc=definition.resolve_relative_path(definition.file_references.moc),
            textures=tuple(definition.resolve_relative_path(texture) for texture in definition.file_references.textures),
            physics=_resolve_optional(definition, definition.file_references.physics),
            pose=_resolve_optional(definition, definition.file_references.pose),
            user_data=_resolve_optional(definition, definition.file_references.user_data),
            display_info=_resolve_optional(definition, definition.file_references.display_info),
            expressions=expressions,
            motions=motions,
            sounds=sounds,
        )

        if require_existing:
            instance.validate_existing()

        return instance

    def iter_all_paths(self) -> tuple[Path, ...]:
        items: list[Path] = [self.moc, *self.textures]

        for optional_path in (self.physics, self.pose, self.user_data, self.display_info):
            if optional_path is not None:
                items.append(optional_path)

        items.extend(self.expressions.values())

        for group_motions in self.motions.values():
            items.extend(group_motions)

        for group_sounds in self.sounds.values():
            items.extend(group_sounds)

        return tuple(items)

    def missing_paths(self) -> tuple[Path, ...]:
        return tuple(path for path in self.iter_all_paths() if not path.exists())

    def validate_existing(self) -> None:
        missing_paths = self.missing_paths()

        if missing_paths:
            raise MissingAssetError(missing_paths)


def _resolve_optional(definition: Model3Definition, relative_path: str | None) -> Path | None:
    if relative_path is None or relative_path == "":
        return None

    return definition.resolve_relative_path(relative_path)
