# Changelog

## 1.2.0

### 2026-12-30

#### Added
- *Load into vehicle* and *Take out of vehicle* for body bags and for the litter with anybody on it. The bag or litter lies on the floor of the truck or helicopter and moves with it. If there is no room, a hint says so. If the vehicle is destroyed, it ends up on the ground next to it.
- Name tag: the actions on a body bag show who is inside, such as *Drag body bag (name)*. Players are shown with their username, also after they respawned or left the server. AI soldiers are shown with their character name.
- *Take gear out of body bag* opens the inventory of the body without taking it out.
- A quick zipper sound when a body goes into a bag.
- *Take the legs* on a casualty who is being dragged. The second person stands at the feet, turns round and leads, the one who was dragging lifts the chest, and both carry on as a two-person carry. When either of them lets go, the casualty is put down.
- *Remove King LT* and *Remove oxygen mask* for people on the litter, with ACE Medical. The item goes into the inventory of the medic, or on the ground if there is no room.

#### Changed
- The body bag has a new model: a glossy black bag, zipped up completely, with loop handles on both sides and at the ends. Hands close around the loops, and the loops follow the hands.
- One person can no longer carry a body bag on the shoulder. They drag it backward by the handles at one end. Two people carry it at the ends and four at the corners, like the litter. Two people at the same end turn round and pull it behind them, walking forward.
- Putting a body in a bag takes 4 seconds on one knee.
- Two-person carry: the rear carrier stands upright and a little further back, and the casualty leans back lower against them. The head of the casualty no longer hangs in front of the rear carrier's eyes in first person.
- Litter and body bag with four people: all four run like a team under a load, with short quick steps, bent knees, the feet close to the ground and the shoulder at the litter pulled down. The litter dips and tilts with their steps and the casualty moves with it. They lean forward into the run.
- The rifle in the free hand is carried between the magazine and the handguard, with the arm hanging down and the muzzle forward and down. The hand fits the M16 (also with a grenade launcher), M21, AK-74 and SVD. Each time, chance decides who holds their rifle like this and who leaves it slung on the back, and all players see the same. Machine guns are always slung.
- The more gear is on the body, the heavier the bag. That slows one person down most and four people least.

#### Fixed
- Somebody who had died only seconds before floated upright next to the person who carried or dragged them, and lay half in the ground when put down. They now hang over the shoulder and lie on the ground like any other body.
- On dedicated servers, shots at people on the litter or in a carry still missed: the server saw them standing upright inside it. Shots now hit where the person is seen, also while they are carried.
- *Tilt head* on the litter did nothing that could be seen. The head now tilts back and stays that way while the casualty is unconscious.

## 1.1.0

### 2026-12-30

#### Added
- Body bags: a *Body bag* in the arsenal. *Put in body bag* on a dead body, then drag it, carry it over the shoulder or load it on a litter. *Take out of body bag* gives the bag back. A bagged body cannot be searched and is not cleaned up by the game.
- Dead bodies can be dragged, carried by one or two people and loaded on a litter.
- *Lie down on litter*: conscious players get on an empty litter that stands on the ground, and can then be carried.
- Ctrl+X (right shoulder + B on a gamepad), the ACE stop-carrying key, lets carriers let go and lets a conscious person get off the litter.
- Key hints of the game at the bottom left show carriers how to let go of the litter, and a conscious person on it how to get off.
- One person can grab the litter at either end and drag it right away. When somebody takes the other end, they carry it. Whoever grabs first leads, also from the rear end.
- *Remove from litter* takes anybody off the litter: wounded, dead or conscious.
- Treatment on the litter: bandaging and the actions of ACE Medical (CPR, tilt head, clear vomit, vitals and others) work while somebody lies on it.
- The folded litter can be held in both hands like a tactical ladder. A blue outline shows where the litter will stand, red if something is in the way. Looking further down brings it closer. Placing it makes the soldier kneel, set the bundle down and unfold it there.

#### Changed
- *Place casualty on litter* is now on the casualty instead of the litter. It appears when an empty litter stands within 3 m of them.
- The folded litter can be put on a number key. It goes back on the back when another weapon is drawn or a casualty is carried.
- Four people with a litter walk 70% faster than one person alone when going forward, up from 50%. Sideways and backward stay at 50%.
- Rear carriers and the litter collide with walls and objects. The leader stops or slides along instead of dragging them through.
- Turning is slower: about 45 degrees per second with a litter and 70 with a two-person carry.

#### Fixed
- People on the litter could not be hit. They can now be wounded and killed.
- Casualties carried by one or two people without a litter could not be hit. They can now be wounded and killed.
- People at the rear of a litter or buddy carry, and people on the litter, could not open the pause menu, inventory, map or task list.
- For players who came near while a casualty was being loaded, or with a slow PC, the litter and casualty stayed on the ground for up to 6 seconds while the carriers walked off, and then jumped after them.
- Errors in the server log when AI, carriers or patients took their place, and when somebody on a carry or litter was moved in Game Master.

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
