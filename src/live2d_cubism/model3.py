from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
import json


@dataclass(frozen=True, slots=True)
class MotionDefinition:
    file: str
    fade_in_time: float | None = None
    fade_out_time: float | None = None
    sound: str | None = None


@dataclass(frozen=True, slots=True)
class ExpressionDefinition:
    name: str
    file: str


@dataclass(frozen=True, slots=True)
class GroupDefinition:
    target: str
    name: str
    ids: tuple[str, ...]


@dataclass(frozen=True, slots=True)
class HitAreaDefinition:
    id: str
    name: str


@dataclass(frozen=True, slots=True)
class FileReferences:
    moc: str
    textures: tuple[str, ...]
    physics: str | None
    pose: str | None
    user_data: str | None
    display_info: str | None
    expressions: tuple[ExpressionDefinition, ...]
    motions: dict[str, tuple[MotionDefinition, ...]]

    def expression_names(self) -> tuple[str, ...]:
        return tuple(expression.name for expression in self.expressions)

    def motion_group_names(self) -> tuple[str, ...]:
        return tuple(self.motions.keys())

    def iter_relative_files(self) -> tuple[str, ...]:
        items: list[str] = [self.moc, *self.textures]

        for maybe_path in (self.physics, self.pose, self.user_data, self.display_info):
            if maybe_path:
                items.append(maybe_path)

        items.extend(expression.file for expression in self.expressions)

        for motions in self.motions.values():
            items.extend(motion.file for motion in motions)
            items.extend(motion.sound for motion in motions if motion.sound)

        return tuple(items)


@dataclass(frozen=True, slots=True)
class Model3Definition:
    version: int
    source_path: Path
    file_references: FileReferences
    groups: tuple[GroupDefinition, ...]
    hit_areas: tuple[HitAreaDefinition, ...]

    @classmethod
    def from_file(cls, path: str | Path) -> "Model3Definition":
        source_path = Path(path).expanduser().resolve()
        data = json.loads(source_path.read_text(encoding="utf-8"))
        file_references = data["FileReferences"]

        expressions = tuple(
            ExpressionDefinition(name=item["Name"], file=item["File"])
            for item in file_references.get("Expressions", [])
        )

        motions = {
            group_name: tuple(
                MotionDefinition(
                    file=motion["File"],
                    fade_in_time=motion.get("FadeInTime"),
                    fade_out_time=motion.get("FadeOutTime"),
                    sound=motion.get("Sound"),
                )
                for motion in group_motions
            )
            for group_name, group_motions in file_references.get("Motions", {}).items()
        }

        groups = tuple(
            GroupDefinition(
                target=item["Target"],
                name=item["Name"],
                ids=tuple(item.get("Ids", [])),
            )
            for item in data.get("Groups", [])
        )

        hit_areas = tuple(
            HitAreaDefinition(id=item["Id"], name=item["Name"])
            for item in data.get("HitAreas", [])
        )

        return cls(
            version=int(data["Version"]),
            source_path=source_path,
            file_references=FileReferences(
                moc=file_references["Moc"],
                textures=tuple(file_references.get("Textures", [])),
                physics=file_references.get("Physics"),
                pose=file_references.get("Pose"),
                user_data=file_references.get("UserData"),
                display_info=file_references.get("DisplayInfo"),
                expressions=expressions,
                motions=motions,
            ),
            groups=groups,
            hit_areas=hit_areas,
        )

    @property
    def root_directory(self) -> Path:
        return self.source_path.parent

    def resolve_relative_path(self, relative_path: str) -> Path:
        return (self.root_directory / relative_path).resolve()

    def iter_resolved_files(self) -> tuple[Path, ...]:
        return tuple(self.resolve_relative_path(relative_path) for relative_path in self.file_references.iter_relative_files())

    @property
    def expression_names(self) -> tuple[str, ...]:
        return self.file_references.expression_names()

    @property
    def motion_group_names(self) -> tuple[str, ...]:
        return self.file_references.motion_group_names()
