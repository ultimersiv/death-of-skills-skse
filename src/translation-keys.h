#pragma once

// every piece of text a player can see, with its English; a key is "$DeathOfSkills_" + the name
// Text: {name} placeholders. Plural: forms split by |, picked by the count {n}. Format: printf, read by the menu.
// Spacing: punctuation and spaces only, and may be translated as nothing
#define DEATH_OF_SKILLS_KEYS(X)                                                                                        \
    /* the death message */                                                                                            \
    X(DeathStreak, Text, "Streak: {n}")                                                                                \
    X(DeathNoSkillLost, Text, "No progress lost")                                                                      \
    X(DeathListSeparator, Spacing, ", ")                                                                               \
    X(DeathSkills, Plural, "{n} skill|{n} skills")                                                                     \
    X(DeathSkillList, Text, "{list}: -{n}%")                                                                           \
    X(DeathLevelList, Text, "{list}: -1 level")                                                                        \
    X(DeathGoldTaken, Text, "{taker} took {amount} {item}")                                                            \
    X(DeathGoldAndSouls, Plural,                                                                                       \
      "{taker} took {amount} {item} and a dragon soul|{taker} took {amount} {item} and {n} dragon souls")              \
    X(DeathGoldName, Text, "gold")                                                                                     \
    X(DeathGoldItems, Plural, "{item}|{item}s")                                                                        \
    X(DeathUnknownTaker, Text, "An enemy")                                                                             \
    X(DeathDragonSouls, Plural, "{dragon} took a dragon soul|{dragon} took {n} dragon souls")                          \
    X(DeathStress, Text, "Stress +{n}")                                                                                \
    X(DeathSentenceSeparator, Spacing, ". ")                                                                           \
                                                                                                                       \
    /* the other notifications */                                                                                      \
    X(NotifyStreakOver, Text, "Your death streak is over.")                                                            \
    X(NotifyDragonSoulsBack, Plural, "A dragon soul returns to you.|{n} dragon souls return to you.")                  \
    X(NotifyNeedsDds, Text, "Death of Skills needs Death Defiance System. Deaths are vanilla.")                        \
                                                                                                                       \
    /* the patrons, and the small pieces the lore stories are built with */                                            \
    X(PatronAkatosh, Text, "Akatosh")                                                                                  \
    X(PatronArkay, Text, "Arkay")                                                                                      \
    X(PatronTsun, Text, "Tsun")                                                                                        \
    X(PatronHermaeusMora, Text, "Hermaeus Mora")                                                                       \
    X(PatronSanguine, Text, "Sanguine")                                                                                \
    X(LoreNumbers, Text,                                                                                               \
      "zero|one|two|three|four|five|six|seven|eight|nine|ten|eleven|twelve|thirteen|fourteen|fifteen|sixteen|"         \
      "seventeen|eighteen|nineteen|twenty")                                                                            \
    X(LoreListSeparator, Spacing, ", ")                                                                                \
    X(LoreListLast, Spacing, " and ")                                                                                  \
    X(LoreSentenceSeparator, Spacing, " ")                                                                             \
    X(LoreSkillCount, Plural, "{n} skill|{n} skills")                                                                  \
    X(LoreSkillsAmong, Text, "{count}, {names} among them,")                                                           \
    X(LoreAmountQuarter, Text, "a quarter of a bar")                                                                   \
    X(LoreAmountHalf, Text, "half a bar")                                                                              \
    X(LoreAmountThreeQuarters, Text, "three quarters of a bar")                                                        \
    X(LoreAmountFull, Text, "a full bar")                                                                              \
    X(LoreAmountPercent, Text, "{n}% of a full bar")                                                                   \
    X(LoreAmountUpTo, Text, "up to {amount}")                                                                          \
    X(LoreWhoHighest, Plural, "your greatest skill|your {n} greatest skills")                                          \
    X(LoreWhoTicked, Text, "every skill you left ticked")                                                              \
    X(LoreWhoEvery, Text, "every skill you have")                                                                      \
    X(LoreLevelRule, Text, ", and one with an empty bar falls a level")                                                \
    X(LoreHours, Plural, "{n} hour|{n} hours")                                                                         \
    X(LoreSleepTimes, Plural, "{hours} {n} time|{hours} {n} times")                                                    \
    X(LoreRestBoth, Text, "sleep {hours} or cure yourself of disease")                                                 \
    X(LoreRestSleep, Text, "sleep {hours}")                                                                            \
    X(LoreRestCure, Text, "cure yourself of disease")                                                                  \
    X(QuizAccept, Text, "Accept the price")                                                                            \
                                                                                                                       \
    /* the menu, both pages */                                                                                         \
    X(MenuWriteFailed, Text,                                                                                           \
      "Could not write DeathOfSkills_custom.ini. Changes apply now but will not survive a restart.")                   \
    X(MenuReset, Text, "Reset to defaults")                                                                            \
    X(MenuResetTitle, Text, "Reset to defaults?")                                                                      \
    X(MenuResetQuestion, Text, "Reset all {page} settings to defaults?")                                               \
    X(MenuYes, Text, "Yes")                                                                                            \
    X(MenuNo, Text, "No")                                                                                              \
    X(MenuOff, Text, "Off")                                                                                            \
    X(MenuNone, Text, "None")                                                                                          \
    X(MenuAny, Text, "Any")                                                                                            \
    X(MenuFormatSeconds, Format, "%.0f s")                                                                             \
                                                                                                                       \
    /* the menu's General page */                                                                                      \
    X(MenuEnable, Text, "Enable Death of Skills")                                                                      \
    X(MenuEnableHelp, Text, "Untick to let deaths through as real deaths, whatever the settings below say.")           \
    X(MenuStandingAside, Text, "Standing aside: you are essential through {reason}, so the game handles deaths.")      \
    X(MenuEssentialBase, Text, "a script calling SetEssential on the player")                                          \
    X(MenuEssentialAlias, Text, "the {alias} alias of quest {quest}")                                                  \
    X(MenuDdsMissing, Text, "Death Defiance System is missing or could not be used, so deaths are vanilla.")           \
    X(MenuNotification, Text, "Messages")                                                                              \
    X(MenuPopup, Text, "Story on each death")                                                                          \
    X(MenuPopupHelp, Text,                                                                                             \
      "A message box tells, as one story, who brought you back and what the death took. Off, a short line in the "     \
      "corner says what it cost. The stories are in DeathOfSkills_Lore_ENGLISH.txt; write your own in "                \
      "DeathOfSkills_Lore_custom.txt beside it.")                                                                      \
    X(MenuNotify, Text, "Corner messages")                                                                             \
    X(MenuNotifyHelp, Text,                                                                                            \
      "A message in the corner when a death streak ends, and when a dragon that took your souls dies and gives "       \
      "them back. With the story off, also what a death cost.")                                                        \
    X(MenuFirstDeath, Text, "Explain the first death")                                                                 \
    X(MenuFirstDeathHelp, Text,                                                                                        \
      "The first time each character would die, they choose who brings them back, and the story tells what a death "   \
      "costs from then on.")                                                                                           \
    X(MenuPatronDefault, Text, "Patron for new characters")                                                            \
    X(MenuPatronDefaultHelp, Text,                                                                                     \
      "Who brings back a character that has not chosen yet. Ask lets each character choose on their first death.")     \
    X(MenuPatronAsk, Text, "Ask")                                                                                      \
    X(MenuPatronCurrent, Text, "This character's patron")                                                              \
    X(MenuPatronCurrentHelp, Text,                                                                                     \
      "Who brought this character back. A change shows from the next death on, and is kept in this character's "       \
      "saves.")                                                                                                        \
    X(MenuPatronNone, Text, "Not chosen yet")                                                                          \
    X(MenuQuiz, Text, "Lore quiz")                                                                                     \
    X(MenuQuizHelp, Text,                                                                                              \
      "From the second death on, your patron asks a question about the Elder Scrolls before the death takes "          \
      "anything. Answer rightly and the death costs nothing; wrongly, and it costs twice; Accept the price costs "     \
      "what a death always does. The questions are in DeathOfSkills_Quiz_ENGLISH.txt.")                                \
    X(MenuReveal, Text, "Tell the right answer")                                                                       \
    X(MenuRevealHelp, Text,                                                                                            \
      "Whether the patron tells you the right answer: after a wrong answer only, or after accepting the price too.")   \
    X(MenuRevealNever, Text, "Never")                                                                                  \
    X(MenuRevealWrong, Text, "When wrong")                                                                             \
    X(MenuRevealMissed, Text, "When wrong or accepted")                                                                \
    X(MenuRecovery, Text, "Recovery")                                                                                  \
    X(MenuHealth, Text, "Health restored")                                                                             \
    X(MenuHealthHelp, Text, "Share of your maximum health you get back. Health above it is never taken away.")         \
    X(MenuRefill, Text, "Refill stamina and magicka")                                                                  \
    X(MenuRefillHelp, Text, "Refills your stamina and magicka to full. Off, they stay as they were.")                  \
    X(MenuRagdoll, Text, "Ragdoll")                                                                                    \
    X(MenuRagdollHelp, Text,                                                                                           \
      "Knocks you over like a body, and you get up on your own a moment later. Not in water or on a horse, and not "   \
      "after a fall, where it could knock you off the ledge you were put back on.")                                    \
    X(MenuProtection, Text, "Protection")                                                                              \
    X(MenuProtectionHelp, Text,                                                                                        \
      "Seconds after a death in which another killing blow is shrugged off and costs nothing.")                        \
    X(MenuEthereal, Text, "Ethereal")                                                                                  \
    X(MenuEtherealHelp, Text,                                                                                          \
      "Become Ethereal for as long as enemies are kept calm, or the protection time if that is longer. Nothing can "   \
      "hurt you while it lasts, and attacking ends it. A fall would be harmless too, so while it lasts, landing from " \
      "a long fall puts you back on solid ground instead, when a deadly fall is set to do that.")                      \
    X(MenuEnemies, Text, "Enemies")                                                                                    \
    X(MenuCalmFor, Text, "Calm for")                                                                                   \
    X(MenuCalmForHelp, Text,                                                                                           \
      "Seconds enemies are kept from fighting you, long enough to get away. Any enemy you hit is free to fight back, " \
      "and so are your followers once you fight.")                                                                     \
    X(MenuCalmRadius, Text, "Calm radius")                                                                             \
    X(MenuCalmRadiusHelp, Text, "How far around you enemies are calmed. 4096 is about 58 metres.")                     \
    X(MenuFormatUnits, Format, "%.0f units")                                                                           \
    X(MenuCalmFollowers, Text, "Calm followers too")                                                                   \
    X(MenuCalmFollowersHelp, Text,                                                                                     \
      "Your followers and your summons stop fighting as well, so they do not break the calm by attacking.")            \
    X(MenuHealEnemies, Text, "Heal enemies")                                                                           \
    X(MenuHealEnemiesHelp, Text,                                                                                       \
      "Share of their maximum health enemies near you get back, with their stamina and magicka to full. Off, they "    \
      "get none of it back.")                                                                                          \
    X(MenuHealBosses, Text, "Heal dragons and bosses")                                                                 \
    X(MenuHealBossesHelp, Text,                                                                                        \
      "Dragons, and the bosses at the end of a dungeon or a lair, get their health back too. Off, a dragon or boss "   \
      "you wounded stays wounded, so a hard fight can be won over several deaths.")                                    \
    X(MenuGold, Text, "Gold")                                                                                          \
    X(MenuGoldShare, Text, "Share lost")                                                                               \
    X(MenuGoldShareHelp, Text,                                                                                         \
      "Share of your gold a death costs. The death streak multiplies it, so at 5% the second death costs 10%. The "    \
      "nearest enemy fighting you takes it if they are within about 15 metres of where you fell, so you can win it "   \
      "back; otherwise you keep it.")                                                                                  \
    X(MenuGoldCreatures, Text, "Creatures take it too")                                                                \
    X(MenuGoldCreaturesHelp, Text,                                                                                     \
      "Animals, monsters and dragons can take the gold as well. Off, only people do: men, mer, vampires and dremora, " \
      "not draugr, falmer or skeletons.")                                                                              \
    X(MenuDragons, Text, "Dragons")                                                                                    \
    X(MenuDragonSouls, Text, "Dragon souls taken")                                                                     \
    X(MenuDragonSoulsHelp, Text,                                                                                       \
      "Dragon souls a dragon takes when it kills you, if you have them. When that dragon dies, whoever kills it, "     \
      "they come back; one that flies off and is never seen again keeps them. Summoned and essential dragons take "    \
      "none.")                                                                                                         \
    X(MenuFalls, Text, "Falls")                                                                                        \
    X(MenuFallMode, Text, "A deadly fall")                                                                             \
    X(MenuFallModeHelp, Text,                                                                                          \
      "Where you land: a death like any other, at the bottom. Solid ground: back where you last stood firmly, at the " \
      "usual cost, so jumping off a mountain is no shortcut down; right after a loading screen, a swim or a ride "     \
      "there is nowhere to go back to, and the fall is a real death. Real death: the fall kills you.")                 \
    X(MenuFallWhereYouLand, Text, "Where you land")                                                                    \
    X(MenuFallSolidGround, Text, "Solid ground")                                                                       \
    X(MenuFallRealDeath, Text, "Real death")                                                                           \
    X(MenuStressAndFear, Text, "Stress and Fear")                                                                      \
    X(MenuStressMissing, Text, "Stress and Fear is not installed, so this does nothing.")                              \
    X(MenuStress, Text, "Stress per death")                                                                            \
    X(MenuStressHelp, Text, "Stress added each time you cheat death. Stress and Fear's stress runs from 0 to 100.")    \
    X(MenuDds, Text, "Death Defiance System")                                                                          \
    X(MenuPriorityPending, Text, "Priority stays {n} until the game restarts.")                                        \
    X(MenuPriority, Text, "Priority")                                                                                  \
    X(MenuPriorityHelp, Text,                                                                                          \
      "Which mod handles a death when more than one built on Death Defiance System could: the highest number wins. "   \
      "At 1 Death of Skills gives way to nearly any other; above 255 it comes before nearly all of them. Takes "       \
      "effect when the game restarts.")                                                                                \
                                                                                                                       \
    /* the menu's Skill Loss page */                                                                                   \
    X(MenuTurnedOff, Text, "Death of Skills is turned off on the General page.")                                       \
    X(MenuLoss, Text, "Loss")                                                                                          \
    X(MenuProgressLost, Text, "Progress lost")                                                                         \
    X(MenuProgressLostHelp, Text,                                                                                      \
      "How much of a full bar toward the next level each skill hit loses. A bar stops at empty: at 50%, a bar at "     \
      "80% drops to 30% and one at 30% empties.")                                                                      \
    X(MenuLoseLevels, Text, "Empty bar loses a level")                                                                 \
    X(MenuLoseLevelsHelp, Text,                                                                                        \
      "A skill hit with an empty bar drops a level and keeps 1% of the bar below, so the next death empties it "       \
      "before another level goes. Turn off with mods that unlock moves at skill levels, such as Honor In Death.")      \
    X(MenuLowestLevel, Text, "Lowest level")                                                                           \
    X(MenuLowestLevelHelp, Text,                                                                                       \
      "No skill drops below this. A skill at or below it with an empty bar is passed over for the next one.")          \
    X(MenuSkillsHit, Text, "Skills hit")                                                                               \
    X(MenuSkillsHitHelp, Text,                                                                                         \
      "How many of your highest ticked skills pay. A skill with nothing left to lose is passed over for the next "     \
      "one. At 18 every ticked skill pays.")                                                                           \
    X(MenuFormatHighest, Format, "Highest %d")                                                                         \
    X(MenuStreak, Text, "Streak")                                                                                      \
    X(MenuStreakMax, Text, "Highest multiplier")                                                                       \
    X(MenuStreakMaxHelp, Text,                                                                                         \
      "Each death before the streak ends multiplies the skills hit and the gold lost: by 2 on the second, 3 on the "   \
      "third, up to this. At 0 or 1 there is no streak and every death costs the same.")                               \
    X(MenuFormatTimes, Format, "%dx")                                                                                  \
    X(MenuStreakDeaths, Text, "Deaths in the current streak: {n}")                                                     \
    X(MenuSleepEnds, Text, "Sleep ends it")                                                                            \
    X(MenuSleepHours, Text, "Hours of sleep")                                                                          \
    X(MenuSleepHoursHelp, Text, "Sleep this long without being woken.")                                                \
    X(MenuSleeps, Text, "Sleeps needed")                                                                               \
    X(MenuSleepsHelp, Text,                                                                                            \
      "How many times you must sleep that long to end the streak. Dying in between starts the count again.")           \
    X(MenuFormatHours, Format, "%.1f h")                                                                               \
    X(MenuCureEnds, Text, "Cures end it")                                                                              \
    X(MenuCureEndsHelp, Text,                                                                                          \
      "Cure disease potions, shrines and spells, and anything else DeathOfSkills_KID.ini tags.")                       \
    X(MenuSkills, Text, "Skills")                                                                                      \
    X(MenuSkillsTicked, Text, "Only ticked skills lose progress or levels.")
