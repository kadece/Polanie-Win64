// Port options: everything the Win64 port adds on top of the original game can be
// switched off here. Stored in polanie.cfg next to the cd=/fd= lines.
// Two presets: "classic" (authentic 1996) and "modern" (the port's defaults).
#ifndef PORTOPTS_H
#define PORTOPTS_H

enum { PRESET_CLASSIC = 0, PRESET_MODERN = 1, PRESET_CUSTOM = 2 };

struct PortOptions {
  int preset;       // PRESET_*: follows from the fields (see portOptsUpdatePreset)
  int groups;       // 1 WC3 control groups (Ctrl set, Shift add, 2x centre), 0 original (Shift set, max 10)
  int dblclick;     // double click selects our units of that type on screen
  int attackmove;   // A + right click
  int returnpost;   // idle units go back after a chase
  int seekshooter;  // units hit from afar look further for the shooter
  int tooltips;     // hints over buttons
  int portraits;    // unit/building portrait in the corner of the map
  int display;      // 0 wide view, 1 stretched in missions, 2 always 4:3, 3 always stretched, 4 integer
  int grab;         // keep the cursor in the window (fullscreen, maximized, missions)
};

extern PortOptions popt;

void portOptsSetPreset(int preset);   // fills the fields (grab is left alone: not a gameplay matter)
void portOptsUpdatePreset(void);      // preset = classic / modern / custom from the fields
void portOptsLoad(void);              // polanie.cfg, then command-line overrides
void portOptsSave(void);              // rewrites polanie.cfg (keeps cd=/fd=)

// command line (osdep/common.cpp, osdep/sdl2.cpp) - applied after polanie.cfg
extern int portCliPreset;    // -classic / -modern, -1 none
extern int portCliDisplay;   // -fill/-aspect/-stretch/-integer/-wide, -1 none

#endif
