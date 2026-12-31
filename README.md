# Buddy Carry and Litter

An Arma Reforger mod for moving casualties and the dead faster with help. Two people can carry a casualty between them, and a folding litter can be carried by two or four.

## Summary

| Carry | Speed compared with one person |
| --- | --- |
| One person (ACE Carrying) | 1.90 m/s |
| One person dragging a loaded litter | +18% |
| Two people, no litter | +28% |
| Two people with a litter | +35% |
| Four people with a litter, going forward | +70% |

- **Buddy carry:** a second person can join a normal ACE carry with *Assist carry*. While a casualty is being dragged, somebody at the feet can use *Take the legs* instead, which turns the drag into the same two-person carry.
- **Litter:** unfold it, log-roll the casualty onto it, pick it up at the front and rear, and fold it again when done.
- **Getting on yourself:** conscious players choose *Lie down on litter*, and press Ctrl+X to get off.
- **Treatment:** casualties can be bandaged and treated with ACE Medical while they are on the litter. The King LT and oxygen mask can be removed there as well.
- **Body bags:** put the dead in a zipped bag. One person drags it backward by its handles, two at the same end pull it walking forward, two or four carry it, and it fits on a litter. Gear on the body makes it heavier, and can be taken out while the body stays inside.
- **Name tags:** looking at a body bag shows who is inside, with the username for players.
- **Vehicles:** body bags and loaded litters go into trucks and helicopters that have free floor space.
- **Walls:** the people at the rear and the litter do not go through walls, and turning takes time.
- **Transport:** the folded litter goes in the launcher slot, visible on the back, or in a large backpack (ALICE or IIFS).
- **Placing:** take the folded litter in both hands and a blue outline shows where it will stand.
- **Weapons:** on the four-person carry, each rifle is either held in the free hand or slung on the back, at random. Machine guns are always slung.
- **Weapon of the casualty:** whoever loads them picks up the weapon they dropped (up to 6 m away) and lays it on their chest. It is back in their inventory, so it is not lost.
- **Arsenal:** the litter and the body bag are available to the US, USSR and FIA factions.

See [CHANGELOG.md](CHANGELOG.md) for everything that has been added.

## How to use

1. Pick up a *Folding litter* from the arsenal.
2. Take it in the hands from the back, with its number key or *Equip* in the inventory, aim the blue outline and press the fire button. Or drop it and choose *Unfold litter*.
3. Carry an unconscious casualty to within 3 m of it. Look at the casualty and choose *Place casualty on litter*.
4. Choose *Grab litter (front)* and *Grab litter (rear)*. Two more people can join for the four-person carry. One person alone drags it.
5. Let go with Ctrl+X, the ACE stop-carrying key. The hint at the bottom left shows it. If one of two people lets go, the other keeps dragging.
6. Choose *Remove from litter* to take somebody off.

## Requirements

- ACE Carrying Dev
- ACE Core Dev

## Known limits

- Not tested yet: the unfolding animation on slopes, and carrying a casualty with another folded litter on the back.
- If the helper's hands aren't free, taking a casualty off the litter falls back to a simple lift.
- Carriers who walk into deep water keep hold of the casualty or litter, and the casualty goes under with them.
- In the buddy carry, the rear person partly blocks the leader's third-person view.
