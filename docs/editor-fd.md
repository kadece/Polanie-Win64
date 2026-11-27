EDITING MAPS
============

By clicking on the button labeled "Editor" you probably expected some kind of map creation program. Unfortunately, this time we are deprived of this luxury, which does not mean that we cannot create a map for this great game on our own. All we need is a text editor (preferably WordPad for Wingrose), an idea and a little patience. Let's start!

---

All maps are contained in one file, namely "Level.dat". We can find it in the "Graf" subdirectory in the main Polan directory. Before any operations, I recommend that you copy this file, and preferably let's make a copy of the entire game so that you can easily return to the "original".

So let's open this file. We will see a lot of strange, meaningless signs. However, it is enough to take a good look and we will notice the Hel Peninsula in front of us. It is one of the maps set in the north of Poland. I suggest you compare it with the map in the "Walkthrough" section of the northernmost mission. We'll see the similarities soon. The maps are built in such a way that each object in the game has a different symbol corresponding to it. When editing maps, pay attention to upper and lower case letters, as they are interpreted differently by the computer. Their list is somewhere below.

First, we should find the map that appears first in the game. Each board is numbered so there should be no problems. Just use the Find function in a given editor and search for number 15 (the first mission in the game has this number). There is only one "15" in the entire file, so you'll find it right away. The editor should highlight the searched text fragment.

This verse includes:
* algorithms for the enemy regarding the tactics to be adopted,
* conditions for completing the mission,
* initial amount of milk (equal to the maximum amount),
* the number that limits the number of buildings.

Below the line that the editor searches for, a map begins. It is made up of components represented by a different sign each.

You can find a list of all elements here.

Editing is very simple. It is enough to enter another character instead of a character. This will replace it with the object represented by the entered character. Remember that buildings need a 3x3 square, so we should leave some space around.

This is best explained with an example. So if you want to place the Main Building, you need the letter H somewhere, and the building will appear in the place shown as x in the diagram below. Rather, there should be no trouble reading :).

   xxx
   xxx
   xxH

Other objects can be placed freely, with the possible exception of rocks and bridges, which must be properly arranged. Below is a tiny recipe for creating an example rock layout (something like a cross).

    ÚÄ·
    ł ş
  ÚÄŮ ÓÄ·
  ÔÍ¸ ÉÍĽ
    ł ş 
    ÔÍĽ

Besides, it's important not to make any radical changes. The file should keep the same structure as before editing. Otherwise, the game may freeze or something else. Remember that this file is read by a computer and each shift character or line is important.

Here you will learn how to set up the type of strategy adopted by the enemy and some other interesting things.

Additionally, we can change the title of the board, but it is only informative.

It is also possible to interfere with the content of the introductory and ending texts for each mission.
They are all stored in the "Level.ini" file, in the "Graf" subdirectory.
Just find the mission you want and change the text. Unfortunately, we cannot use Polish letters directly, we have to replace them with other characters (this is also how we get Polish characters by writing the names of special characters). So to get Polish characters, enter:

    ą ę ć ł ń ó ś ż ź
    † ‘ Ť ’ ¤ ˘ ž § ¦

---

Actually, that's probably all I know about map editing. Some things have not been discovered yet, but I think that in the near future they will not protect themselves from being decoded.

If you find something cool that I have not noticed here, write to me. I also look at new maps, news and generally everything related to Polans with a nice eye. Thx!

SYMBOLS
=======

 TODO
 see <a href="https://jprokulewicz.github.io/polanie_edytor_symbole.html">https://jprokulewicz.github.io/polanie_edytor_symbole.html</a>

ALGORITHMS
==========

** D **

Indicates the type of tactic adopted by the opponent.

* D0 - the enemy has a village, creates cows and new units that he sends towards you in small groups,
* D1 - the enemy attacks our village in several turns, does not create new units,
* D2 - the opponent does nothing but wait, does not create cows or new units,
* D3 - no control.

** E **

Indicates endings, i.e. the conditions for completing a mission.

* E0 - you must destroy everything except the building marked with T # (# stands for the building number from left-top to 0, and the upper limit of the number of buildings you have),
* E1 - the goal of the mission is to find the visitor marked with * and bring him to the place marked with ^.
** Then T denotes the type of a given guest:
** 00 - cow,
** 01 - woodcutter,
** 02 - hunter,
** 03 - priestess,
** 04 - priest,
** 05 - swordfish,
** 06 - swordfish,
** 07 - knight,
** 08 - bear,
** 09 - striga.
** Additionally, the same line should contain (you do not need to!) The name of the special unit in two asterisks, e.g. * Mirko * . Polish letters can be obtained similarly to the mission introductory texts. It will appear during the game when you click on a given character.
* E2 - the condition for completing the mission is to build a certain number of huts, this number is defined by the T # parameter (# represents the target number of buildings).

** M **

It means the maximum amount of milk we can have.
It is equal to the initial state.
What is the highest value we can set to 9.

* M0 - no milk, it is used in missions where we do not have a village.
* M1 - one "dash" of milk,
.......
* M9 - nine "dashes", the maximum possible amount of milk in the game.

** G **

Optional letter, only one form.
Adding it causes the appearance of randomly selected units from time to time on the fifth field from the top, at the western border of the map. We must remember to release this field, otherwise the units will not appear.

** N **

It's hard to say but I think there is some internal board numbering or something. In any case, it shouldn't be changed.

We make changes to the strategy, the amount of milk, etc. by editing the first line that begins the map.

