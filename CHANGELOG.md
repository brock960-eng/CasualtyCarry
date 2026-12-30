# Changelog

## 1.0.2

### 2026-12-30

#### Added
- After loading, the soldier fetches the weapon the casualty dropped (up to 6 m away) and lays it on their chest. The weapon goes back into the casualty's inventory and stays on their chest while they are on the litter. A long gun they still carry is laid there too.

#### Changed
- *Assist carry* and *Place casualty on litter* are only for unconscious casualties carried or dragged with ACE Carrying. Prisoners of ACE Captives are left alone. This is checked again when the action runs and just before the casualty is moved.
- Litters do nothing at all while nothing happens to them. They wake up when somebody grabs, loads, folds or moves them.
- Carrying takes about a third of the processor time it took before. Poses are updated less often far away, and not at all out of sight or on dedicated servers.
- Nearby casualties are no longer searched for again and again.
- Somebody who dies on the litter stays on it until they are taken off.
- Loading a casualty follows real litter drill: the litter is stood on its edge against the casualty's back, then both are lowered together. The casualty stays on the ground while being rolled instead of floating above it.
- The loader carries the litter to the casualty by hand and keeps hold of the pole on slopes.
- Taking a casualty off the litter: a helper raises the edge of the litter, moves their weapon behind their back, lets them down onto the ground and lays the litter aside. Takes about 8 seconds.
- Fixed: a casualty lying a little over 4 m from the litter jumped onto it before being rolled.
- Walking looks natural: arms swing with the opposite leg, hips and shoulders turn, and the body rises over the standing leg.
- The loader kneels on one knee, bends with a round back, uses their weight to pull and looks at what they are doing.
- The casualty's shoulders roll before the hips, and their head and legs move with the steps of the bearers.
- The litter moves slightly with each step, and bearers put one foot ahead to lift it.
- Limp arms and legs are put in order before the roll instead of snapping into place.

#### Fixed
- Together with many other mods, the lists of this mod could go over a limit of the game and scripts did not compile.
- Bearers who become a spectator or get another character let go. Speed and controls go back to normal.
- Players who came near a loaded litter later did not know who was on it.
- Backpacks, weapons and other things that were already hidden stay hidden after a carry.
- Loading sometimes stopped halfway because the game had not taken the casualty onto the litter.

## 1.0.0

### 2026-12-29

#### Added
- The folded litter fits the launcher slot and shows on the back: upright without a backpack, strapped underneath with one.
- *Pick up* slings the litter on the back when a weapon slot is free, otherwise it goes in the backpack.
- The slung litter gets no number key and goes straight back if something draws it.

### 2026-12-28

#### Added
- Two-person buddy carry that joins an ACE carry with *Assist carry*.
- Folding litter item, with an arsenal entry for the US, USSR and FIA factions.
- Two-person and four-person litter carry.
- Litter model with physically based textures, based on military quad-fold litters.
- Walking, gripping and carrying poses for bearers and casualty, which also follow slopes.
- Animated unfolding and folding of the litter.
- Animated log roll when a casualty is loaded.
- One person can drag a loaded litter after the other lets go, from either end.
- Rifles are held in the free hand on the four-person carry. Machine guns and similar heavy weapons stay slung on the back.
- Multiplayer support.

#### Changed
- Buddy carry speed is 28% faster than one person, down from 35%.
- Hands grip the litter handles, rifles and casualty properly instead of clipping through them.
- The buddy carry has new front and rear hand positions: behind the knees and under the armpits.
- The litter opens clear of the person unfolding it.

#### Removed
- Straps over the casualty on the litter.
