---
name: create-sprites
description: Create, edit, and standardize 2D game sprites, sprite sheets, animation frames, and pixel-art asset sets. Use when Codex needs to make or refine sprites for characters, enemies, NPCs, weapons, items, tiles, VFX, or UI icons; define sprite art direction; keep palette, silhouette, perspective, and proportions consistent across variants; prepare transparent-background outputs; or turn one approved sprite into a reusable asset family.
---

# Create Sprites

Create production-ready sprite briefs and, when the environment supports it, generate or edit the raster assets needed by the project. Keep sprite work aligned with the game's readability, technical constraints, and existing visual language.

## Workflow

1. Inspect the project context before inventing a style. Look for existing sprite sheets, frame sizes, palette choices, camera angle, and naming conventions.
2. Define the sprite spec before generating anything. Capture role, view, style, canvas size, animation list, transparency rules, palette limits, and export target.
3. Choose the execution path:
   - If the user wants actual raster output or edits to an existing sprite, use `$imagegen` when it is available in the environment.
   - If the user mainly needs planning, prompting, naming, export specs, or shot direction, produce those directly.
4. Validate the direction with the smallest useful artifact first: one idle frame, one icon, or one approved base sprite.
5. Expand only after the base direction is approved, then package the result with explicit filenames, dimensions, frame order, and assumptions.

## Match Existing Art

When the repo already contains game art:

- Inspect existing files before creating new ones.
- Match camera angle, line weight, readability at gameplay scale, and palette saturation.
- Prefer extending the current visual language over introducing a new one.
- Reuse established frame sizes unless there is a strong reason to change them.

If no art direction exists, choose a coherent default and state it clearly.

## Build The Sprite Brief

Capture this information up front whenever possible:

- Subject and gameplay role
- Faction, mood, or theme
- View and facing directions
- Pose or idle silhouette
- Canvas size and target on-screen size
- Animation states and frame counts
- Palette rules and contrast targets
- Background and transparency requirements
- Export format and naming
- Must-keep elements and avoid list

Read `references/prompt-recipes.md` for prompt templates and a compact checklist.

## Generation Rules

- Start with the smallest artifact that can validate the direction.
- Lock silhouette, proportions, and palette before building full animation sets.
- Keep gameplay readability above decorative detail.
- For pixel art, avoid accidental blur, muddy ramps, and inconsistent light direction.
- For top-down or isometric sets, keep horizon, foreshortening, and shadow placement stable across all variants.
- For enemy and item sets, make rarity or danger readable by shape first and color second.

## Editing Rules

When modifying an existing sprite:

- Preserve the original canvas, alignment, and transparent padding unless the user asks to change them.
- Change one dimension of the problem at a time: palette, silhouette, accessory, frame cleanup, or background handling.
- Repeat non-negotiable invariants in every edit prompt.

## Output Requirements

Always return:

- what was created or planned
- exact dimensions and frame counts
- saved paths or intended output paths
- any assumptions you had to make
- the next logical expansion step if the request is part of a larger set
