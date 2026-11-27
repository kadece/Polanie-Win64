WINDOWS XP
==========

This section is a reply to many e-mails that I have just received from you, visitors of this site. It will describe ways of dealing with running Polans under different operating systems. Only Windows XP for now, but in the future I plan to post descriptions for other platforms here. Any questions or ambiguities in the descriptions should be reported on the forum or directly to me. I will try to help as much as possible.


Clearing | VDMSound
-------------------

This method will be based on the use of a program called VDMSound. This application, in short, is used to emulate DOS applications, allowing you to use all the hardware benefits such as a sound card or a joystick. The most important thing for us is that this program will allow us to play floppy Polans under Windows XP.

First of all, we need to download this program. This can be done here or directly on the authors page. The link is at the end of the text. We install the program. The setup program will ask you to select the components to install. Additionally, mark the "Utilities" tab. The rest of the installation should go smoothly. After the recommended restart of the computer, if not already done, install Polan. Then open the game directory and right-click on the 'Setup.exe' file. In the context menu that we will see, there should be an item 'Run with VDMS' - it is a sign that the program has been correctly installed. We choose her. Click "Next". On the next board, mark the check mark next to the "Adda shortcut to my desktop" option, if we want to create a shortcut to Polany on the desktop. Then we give "Finish".

Here a problem may arise which will show the display of the word 'Divide error' on a black background. If so, close the program window with a cross. Let's try to run the 'Setup.exe' program again, preferably using this shortcut on the desktop. If the same problem occurs - keep trying until it succeeds. Five tries should do the trick. I noticed that it takes more tries on AMD processors, but it should also work in the end. The music and sound configuration program will start. We turn on the sound and music by pressing the two highest located buttons. The settings should be as follows: IRQ 7, PORT 220, DMA 1. Alternatively, if there are any problems with the sound, you can try changing to IRQ 5. Click on "Save" and exit.

Then, in the Windows system, right-click on the 'Polanie.exe' file and perform the same steps as in the case of the previous file. Another shortcut will appear on the desktop, this time to the game itself. We're trying to fire up. In the event of a 'Divide error' you know what to do. As I wrote earlier, in case of problems with the sound, you can change the setup to IRQ 5 and it should work. In the game itself, you may need to speed up or slow down the game - this can be done in the options. Besides, everything should work.

The computer I was able to run on has an Intel Celeron 1200MHz processor and SB Live 5.1 Player sound card. The rest of the components should not play a role. I also tried to do the same on a computer with an integrated sound card and unfortunately there were problems with the sound - for example, after clicking on a character, we hear noises in taunts. The music worked fine.

Address to the VDMSound website: ntvdm.cjb.net


Clearing CD | sapucdex
----------------------

In the case of the plate version, it is a bit easier. All we need is a tiny cd-rom emulation program called sapucdex. You can download it here. We simply install the CD version of Polan and unpack the two files contained in 'sapucdex1.0.0.5.zip' into the game directory. Then select the Start Menu -> Run ... (or Run ... in English versions) and run the "cmd" command in the opened window, go to the game directory. In general, you will be able to do this with the command "cd cd: \ games \ polanie", as long as you didn't change the settings during the installation. In the game catalog, enter "sapucdex" and confirm with Enter. The text 'sapucdex' should appear in the blue bar of the current window.

As in the floppy version, configure the sound by running 'setup.exe' and start the game. There should be no problems like 'Divide error'. Everything should work normally. I don't know why, but unfortunately the sound doesn't work (at least for me) during the introductory videos. Well, this is probably not a big problem. For the sake of convenience, so that you don't have to go to 'cmd' every time and type the same commands in the console, you can create a 'start.bat' file with the following content:

sapucdex
clearing

The same can be done for the file 'setup.exe', although usually there is no need to do so. Well, have fun playing. :)

