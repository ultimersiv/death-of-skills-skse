# Death of Skills - Death Alternative SKSE

Dying in Skyrim means reloading and replaying whatever you did since your last save. With this mod you cheat death and
carry on instead, set back a little in your skills and a little poorer.

## What happens when you would die

- Your three highest skills each lose half a full progress bar toward their next level, or a level when the bar is
  already empty
- You lose 5% of your gold, 10% on the second death in a streak, 15% on the third and so on, up to 25% at the fifth.
  The nearest enemy fighting you pockets it if they are within about 15 metres of where you fell, so you can win it
  back. Only people take gold, not beasts, monsters or dragons. With no enemy that close you keep it, after a fall too
- If a dragon kills you, it takes one of your dragon souls. When that dragon dies, whoever kills it, the soul comes
  back; a dragon that flies off and is never seen again keeps it. Essential dragons such as Alduin, and summoned
  ones, take none
- If a fall kills you, you are put back where you last stood firmly before it, so jumping off a mountain is no
  shortcut down. Right after a loading screen, a swim or a ride there is nowhere to go back to, and the fall is a real
  death. Falls can also be real deaths every time, or deaths like any other
- With [Stress and Fear](https://www.nexusmods.com/skyrimspecialedition/mods/116522) installed, each death also adds
  10 stress, and the message says by how much
- You drop to the ground like a body and get up a moment later, with your health back. Turn
  `[Recovery] bRestoreStaminaMagicka` on to get your stamina and magicka back too
- Every enemy around you stops fighting and stays calm for 30 seconds, long enough to get away. Enemies that turn up
  during that time are calmed as they arrive. Undead, daedra, dragons, automatons and summons cannot be calmed, so
  they are stopped every time they start again instead
- Your followers stop too, so they do not start it all again. Hit an enemy and it is free to fight back, and so are
  your followers
- Enemies get 90% of their health back, and their stamina and magicka, so you cannot win a fight by dying in it. Dragons and the bosses
  at the end of a dungeon or a lair keep their wounds, so a hard fight can be won over several deaths
- For 10 seconds another killing blow is shrugged off without costing anything
- You are ethereal for as long as enemies are calmed. Attacking ends it. A fall would be harmless too, so while it
  lasts, landing from a long fall puts you back on solid ground instead, as long as falls are set to do that. A dive
  into deep water leaves you in the water
- Once you are back on your feet, a message box tells what happened as a story: who brought you back, what the
  death took, and how the death streak ends. The stories darken as a streak goes on, and each one is picked from a
  pool, never the same line twice in a row. Set `[Popup] bEnabled = false` for a short line in the corner instead
- The first time you would die, the game stops on the killing blow and asks who you called to with your last
  thought: Akatosh, Arkay, Tsun, Hermaeus Mora or Sanguine. That patron tells every story after, and their first one
  explains what a death costs with your settings. Each character chooses once; the menu can change it later
- From the second death on, your patron asks a question of lore before the death takes anything: Tamriel's gods,
  peoples, books and history, never Skyrim's own story, so it spoils nothing even in the first hour.
  Answer it rightly and the death costs nothing; wrongly, and it costs twice; or choose "Accept the price" and pay
  what a death always costs. Easy questions come early in a death streak and hard ones late, and none comes back
  before the rest of its pile has been asked. Set `[Quiz] bEnabled = false` to have every death simply cost what it
  costs

Your character level, your perks and your experience toward the next character level are never touched. Progress and
levels you lose come back the normal way, by using the skill.

Whenever the game or another mod makes you essential for a while, Death of Skills stands aside and lets it handle the
death its own way, with no skills, gold, dragon souls or streak lost: a lost brawl, the Companions' werewolf rampage,
dying inside a Black Book (you wake up back where you read it), Blood and Grit's duels, an active Dark Crystal from
Lost Grimoire and a ready phylactery from Undeath all work as they always have.

## Death streaks

Dying again before you rest costs more. The second death since you last rested hits your six highest skills, the
third nine, and so on up to fifteen at the fifth, each losing the same half bar, or a level when its bar is empty. A
streak spreads to more skills instead of taking more from each. Sleeping for six hours or more, or curing yourself of
disease with a potion, a shrine or a spell, ends the streak and the next death hits three skills again.
Set `[Streak] iSleeps` higher to need more than one such sleep; dying in between starts the count again.

## Skills

A bar never goes below empty: at the default half bar, one at 80% drops to 30% and then to empty, one at 30% empties
at once. The next death that hits an empty bar takes a level and leaves 1% of the bar below. The death after that only
empties the 1%, so a skill loses at most one level every two deaths, and winning the level back takes nearly a full
bar. A skill you have just levelled up has little or nothing in its bar, so a death soon after can take that level
back. No skill drops below level 5; one at or below it with an empty bar is passed over for the next.

You can change how much each death takes, set the lowest level, turn level loss off so that only progress goes, pick
which skills can pay, have more or fewer of your highest pay, or have every skill pay.

## Requirements

[SKSE](https://skse.silverlock.org/)

[Address Library](https://www.nexusmods.com/skyrimspecialedition/mods/32444)

[Death Defiance System](https://www.nexusmods.com/skyrimspecialedition/mods/167571) and its own requirements

No DLC needed.

Optional: [SKSE Menu Framework](https://www.nexusmods.com/skyrimspecialedition/mods/120352) for the in-game menu

Optional: [Keyword Item Distributor](https://www.nexusmods.com/skyrimspecialedition/mods/55728), to choose which cures
end a streak. Without it any cure disease effect does.

Optional: [Stress and Fear](https://www.nexusmods.com/skyrimspecialedition/mods/116522), for the stress each death adds.

Without Death Defiance System nothing changes and deaths stay vanilla; a message says so when you load a game.

## Installing

Install the archive with your mod manager. There is no plugin, so it takes no load order slot and can be added to or
removed from a game in progress. Skill progress and levels already lost stay lost if you remove it, and so do dragon
souls a dragon still holds.

## Compatibility

### Other death mods

Use one death alternative at a time. Death of Skills does not work alongside:

- Other mods built on Death Defiance System, such as Shades of Mortality and Stages of Suffering. Only one of them
  handles each death: the one with the highest priority, or either one when they tie. Death of Skills sits at 1, so it
  gives way to nearly any other; raise `[General] iPriority` to put it first. It takes effect when the game restarts
- Mods that catch your death their own way before Death Defiance System sees it: Acheron, Death Alternative and its
  add-ons, Shadow of Skyrim, Respawn - Death Overhaul, Defeat and the like
- Anything that keeps the player essential all the time, since Death of Skills then always stands aside. The menu says
  so, and `DeathOfSkills.log` (in `Documents/My Games/Skyrim Special Edition/SKSE`) names what made you
  essential. A script can leave the flag behind, for instance a Blood and Grit duel left unfinished; `setessential 7 0`
  in the console clears it

Deaths caused directly by a script, such as a quest calling Kill on you, are left alone and stay real deaths.

### Mods that change vanilla spells

Instead of a plugin of its own, the mod borrows two spells from Skyrim.esm: a calm effect from a Daedric quest and the
first word of Become Ethereal. Before using either, it checks that it is still the kind of spell it expects. If another
mod has turned one into something else, that part switches itself off and `DeathOfSkills.log` says so, and the rest
of the mod carries on.

Shout overhauls often change Become Ethereal, and whatever they add comes along while you are ethereal after a death:
with Stormcrown you also heal for a moment. If you would rather not have that, turn `[Recovery] bEthereal` off. The
Unofficial Skyrim Special Edition Patch and Thunderchild only give it a script fix, which changes nothing here.

### Skills

- Adamant's Hand to Hand keeps the Lockpicking and Pickpocket slots, so Hand to Hand and Security pay like any other
  skill and show under their own names
- Skills added through Custom Skills Framework, and mods built on it such as Skills of the Wild, are never touched
- Skill uncappers and mods that change how fast skills level are fine: the loss is part of the bar, however much
  experience the bar takes. A lost level gets the bar of the level below, worked out from the game's skill settings.
  A mod that works out bars its own way keeps the old, larger bar, so winning the level back costs a little more
- Perk overhauls are fine: perks are never taken away, even when a skill drops below the level a perk needs
- Mods that unlock movesets or abilities at skill levels, such as Honor In Death and For Honor Reforged, take them
  away again when a level drops. Set `[Loss] bLoseLevels = false` to lose only progress

### Dragons

Dragon overhauls and mods that change how a dragon's soul is absorbed are fine. A dragon is anything with the game's
dragon keyword, and the soul it took comes back when it dies, whether or not you absorb its own.

### Combat and animation

Combat AI overhauls may have enemies try to start the fight again; the mod stops them every frame for as long as
the calm lasts, so they still leave you alone. Get-up animation replacers and ragdoll mods change how the fall looks,
not what happens. Mods that change `fJumpFallHeightMin`, the height fall damage starts at, are followed: a fall only
counts once it passes that height. Paragliders, and anything else that brings you down slowly, are not falls: coming
down slower than about 300 units a second for over half a second is a glide, however far it goes, and a fall after it
counts from where the glide ended.

## Configuration

Settings live in `Data/SKSE/Plugins/DeathOfSkills.ini`, which also explains each one. Do not edit that file; it is
overwritten on update. Create `DeathOfSkills_custom.ini` beside it and copy in only the lines you want to change:

```ini
[Loss]
; each skill hit loses a full bar, not half of one
iProgressPercent = 100
; every skill pays, not just your three highest
iSkillCount = 18
; skills only lose progress, never a level
bLoseLevels = false

[Streak]
; every death costs the same
iMax = 0

[Skills]
; Smithing never loses progress or levels
bSmithing = false

[Enemies]
; a whole minute to get away
fCalmSeconds = 60.0
```

The stories are in `Data/SKSE/Plugins/DeathOfSkills/DeathOfSkills_Lore_ENGLISH.txt`. Each `[Section]` there is a pool
of lines, one picked per death, and the file's comments say what each pool is for. To write your own, create
`DeathOfSkills_Lore_custom.txt` beside it: every section in it replaces the one of that name, with as many lines as you
like. A line with a mistake in it is left out and named in `DeathOfSkills.log`.

The questions are in `DeathOfSkills_Quiz_ENGLISH.txt` in the same folder, with a `DeathOfSkills_Quiz_custom.txt`
working the same way. Its comments say how a question is written: an id, a difficulty, the question, the right answer,
and where the wrong answers come from.

Anything you leave out keeps its default. Notes go on their own line starting with ;, since a number with text after
it is ignored and the default is used.

To switch the whole mod off without uninstalling it, set `[General] bEnabled = false`. Deaths are then real deaths
again.

`DeathOfSkills_KID.ini` in the Data folder decides what ends a streak when Keyword Item Distributor is installed. It
tags every cure disease effect. It is overwritten on update too, so to tag more put your own lines in another file
ending in `_KID.ini`.

## In-game menu

With [SKSE Menu Framework](https://www.nexusmods.com/skyrimspecialedition/mods/120352) installed, every setting but
the stories is also in the Mod Control Panel under Death of Skills. The General page has the on/off switch, the story
on each death, the corner messages, the first death and the patrons (for new characters, and the loaded character's
own), the lore quiz, the recovery, what happens to enemies, gold, dragon souls, falls, the stress a death adds and the
Death Defiance System priority; the Skill Loss page has the loss, the death streak
with its current count, and every skill. Changes take effect at once, apart from the priority, which waits for a
restart. They are saved to `DeathOfSkills_custom.ini`. A setting put back to its default is taken out of that file
again. Saving from the menu rewrites the whole file, which drops comments at its very end and any line it cannot read,
so the file as it was before your first change each session is kept as `DeathOfSkills_custom.ini.bak`. Each page has a
Reset to defaults button for its own settings.

The menu is optional. Without the framework the mod works the same, and the ini is the way to change it.

## Translating

Everything the mod shows (the short death message, the other notifications, the small pieces the stories are built
with, and the menu) is read from `Data/Interface/Translations/DeathOfSkills_<LANGUAGE>.txt`, where `<LANGUAGE>` is the game's `sLanguage`,
for example `DeathOfSkills_RUSSIAN.txt`. Only `DeathOfSkills_ENGLISH.txt` ships with the mod. A translation needs no
rebuild:

1. Copy `DeathOfSkills_ENGLISH.txt` and rename the copy for your language.
2. Translate the text after the tab on each line. Leave the `$DeathOfSkills_...` keys as they are.
3. Save it as UTF-16 LE with a BOM, as xTranslator and the game's own translation files use.

Rules for the text:

- `{name}` placeholders are filled in by the mod. Move them wherever your language needs them, or leave one out, but
  do not invent new ones: a line with a placeholder its English lacks is ignored.
- Lines whose English has a `|` hold plural forms, such as `{n} skill|{n} skills`. Give, in this order:
  - two forms (1 | the rest): English, German, Italian, Spanish, and French, where 0 takes the first too
  - three forms (1 | 2-4 | 5 and up): Russian, Ukrainian, Belarusian, Polish, Czech and Slovak; the mod works out
    21, 22-24 and so on for each
  - one form: Japanese, Chinese and Korean

  The game's language picks the rule. A file shipped under another language's name can set its own with a line
  `$DeathOfSkills_Plural`, a tab, and one of `one-other`, `french`, `east-slavic`, `polish`, `czech` or `none`.
- The `MenuFormat` lines are printf formats for the menu's sliders. Keep their `%d`, `%.0f` or `%.1f` exactly, and
  write `%%` for a percent sign; a line that changes them is ignored.
- `DeathListSeparator`, `DeathSentenceSeparator`, `LoreListSeparator`, `LoreListLast` and `LoreSentenceSeparator`
  hold only the punctuation and spaces that join a list, the parts of the death message or two sentences. Keep their
  spaces, or leave them empty where your language joins sentences with none.
- A missing line, or any other line left empty, shows the English. `DeathOfSkills.log` says how many lines were read
  and names any that were ignored.

The stories themselves are a second file: copy `Data/SKSE/Plugins/DeathOfSkills/DeathOfSkills_Lore_ENGLISH.txt` as
`DeathOfSkills_Lore_<LANGUAGE>.txt` in the same folder and translate its lines, keeping the `[Section]` names and the
`{name}` placeholders. It is UTF-8, and `\n` starts a new line. A section your file leaves out is told in English, so
a translation can be done a part at a time. A message box shows about 13 lines, so keep lines about as long as the
English ones.

Skill names, the gold item's name and the names of people come from the game, so they are already in its language.
`DeathGoldItems` puts the gold item's name in the plural; write it as `{item}` alone if your language cannot do that
by adding an ending.
The menu's own section and page names (Death of Skills, General, Skill Loss) stay English, and whether the menu can
show Cyrillic or Chinese letters depends on the font SKSE Menu Framework uses.

## Building

```
git clone --recurse-submodules <this repo>
xmake f -m releasedbg -y
xmake package
```

That produces `build/packages/DeathOfSkills-<version>.zip`, laid out for a mod manager. To copy the DLL straight into
a mod folder on every build instead, set `XSE_TES5_MODS_PATH` to your mod manager's mods directory before running
`xmake`. Requires xmake 3.0 or newer and MSVC with C++23.

Run the unit tests with `xmake build tests` followed by `xmake test`.

## Credits

Death of Skills owes a great deal to two mods:
[Stages of Suffering](https://www.nexusmods.com/skyrimspecialedition/mods/146568) by aljo and Styyx, and
[Shades of Mortality](https://www.nexusmods.com/skyrimspecialedition/mods/136825) by Styyx. If you would rather have
injuries than lost skills, play those.

## License

Copyright (c) 2026 Ultimersiv

This program is free software: you can redistribute it and/or modify it under
the terms of the GNU General Public License, version 3, as published by the
Free Software Foundation.

This program is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with
this program. If not, see <https://www.gnu.org/licenses/>.
