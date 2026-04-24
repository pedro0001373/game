# Sprite Prompt Recipes

Use these templates when a request needs tighter art direction or better consistency across multiple sprites.

## Sprite Spec Checklist

Collect these details before generating a full set:

- genre and gameplay role
- camera view: side, top-down, isometric, portrait, icon
- style: pixel art, painted, low-detail, chunky, realistic
- frame size and target scale in game
- number of frames per state
- palette size or color constraints
- outline, shading, and shadow rules
- transparent background requirement
- export format: single PNGs, sprite sheet, atlas, metadata

## Base Sprite Prompt

```text
Asset type: 2D game sprite
Primary request: <what to create>
Subject: <character, enemy, item, tile, VFX>
Gameplay role: <player, boss, pickup, prop>
View: <side / top-down / isometric / icon>
Style/medium: <pixel art / painted sprite / cel-shaded sprite>
Composition/framing: centered subject, full readable silhouette, even padding
Lighting/mood: one clear light direction, readable values
Color palette: <limited palette or saturation notes>
Animation target: <single frame or state name>
Constraints: transparent background, no text, no watermark, no cropped limbs, production-ready game asset
Avoid: blurry edges, noisy texture, inconsistent anatomy, extra props not requested
```

## Variant Prompt

Use after one sprite is approved.

```text
Create a variant of the approved sprite while preserving silhouette language, camera angle, palette logic, line weight, and gameplay readability.
Change only: <weapon / armor / faction color / rarity accent / facial detail>.
Keep: frame size, transparent background, character proportions, padding, and overall style.
```

## Animation Expansion Prompt

```text
Expand the approved base sprite into an animation set.
States: <idle / walk / attack / hurt / death>
Frames per state: <counts>
Keep the same frame size, anchor point, silhouette proportions, palette, and light direction across every frame.
Preserve clean spacing for sprite-sheet export.
```

## Quick Quality Check

Approve a sprite set only if:

- the silhouette reads clearly at gameplay size
- the frame bounds stay consistent
- the background is truly transparent when requested
- palette and lighting stay stable across variants
- details support gameplay readability instead of cluttering it
