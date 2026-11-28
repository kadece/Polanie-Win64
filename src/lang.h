#pragma once
// Language of texts drawn by the code (osdep/common.cpp: -pl / -en).
// Polish (default) matches the original Polanie CD graphics, which have
// Polish text baked in; English is meant for the translated graf.dat of
// the polanie-game project.
extern bool langEn;
#define TR(pl, en) (langEn ? (char *)(en) : (char *)(pl))
