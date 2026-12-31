/* The progress file on the PC, with a small storage in memory: save.sh. A new game, half-way, everything won, an older file, a broken one, a power cut while it writes */
#include "../../source/profile.h"
#include "../../source/armoury.h"
#include "../../source/campaign.h"
#include "../../source/input.h"
#include <stdlib.h>
#include <string.h>
#define saveGameLoad noLoad
#define saveGameStore noStore
#include "nopics.h"
#undef saveGameLoad
#undef saveGameStore
#undef SYS_Report
#define SYS_Report(...) do { } while (0)
#define ATTRIBUTE_ALIGN(x)
#define ISFS_OPEN_READ 1
#define ISFS_OPEN_WRITE 2
typedef int32_t s32; const Mode *mode; int menuPad[2] = {0, -1}; bool menuFresh() { return true; } float menuAge() { return 1; } void menuOpen(Menu, int, int) {} void menuPartner(int) {} int partnerWaits(int) { return -1; } void modeStart(const Mode &, int, int) {}
/* two files at most, as big as ours */
static struct Disk { char name[40]; char data[2048]; int size; bool used; } disk[4]; static int broke = 99;     /* broke: after so many calls the power goes */
static bool power() { return broke-- > 0; }
static int at(const char *n) { for (int i = 0; i < 4; i++) if (disk[i].used && !strcmp(disk[i].name, n)) return i; return -1; }
static s32 ISFS_Initialize() { return 0; }
static s32 ISFS_Open(const char *n, int) { const int i = at(n); return i < 0 ? -106 : i; }
static s32 ISFS_Close(s32) { return 0; }
static s32 ISFS_Read(s32 f, void *p, u32 n) { const int k = disk[f].size < (int)n ? disk[f].size : (int)n; memcpy(p, disk[f].data, k); return k; }
static s32 ISFS_Write(s32 f, const void *p, u32 n) { if (!power()) { memcpy(disk[f].data, p, n / 2); disk[f].size = n / 2; return -1; } memcpy(disk[f].data, p, n); disk[f].size = n; return n; }
static s32 ISFS_CreateFile(const char *n, u8, u8, u8, u8) { if (!power()) return -1; if (at(n) >= 0) return -105; for (auto &d : disk) if (!d.used) { d.used = true; d.size = 0; strcpy(d.name, n); return 0; } return -1; }
static s32 ISFS_CreateDir(const char *, u8, u8, u8, u8) { return 0; }
static s32 ISFS_Delete(const char *n) { if (!power()) return -1; const int i = at(n); if (i < 0) return -106; disk[i].used = false; return 0; }
static s32 ISFS_Rename(const char *a, const char *b) { if (!power()) return -1; const int i = at(a), k = at(b); if (i < 0) return -106; if (k >= 0) disk[k].used = false; strcpy(disk[i].name, b); return 0; }
bool useBar; void Track::doubt(bool) {}
#define SLOTS SAVE_SLOTS
#include "../../source/save.cpp"
#undef SLOTS
/* the story is not played here, only the map asks for it */
#include "../../source/story.h"
const Chapter chapters[REGIONS] = {}; bool chapterDone(int) { return false; } int chapterFrom(int) { return -1; } int chapterRooms(int) { return 0; } bool chapterSpared(int) { return false; } bool turnipFound(int) { return false; } void storyBegin(int, int, int, int) {}
static int bad; static void check(const char *what, bool ok) { printf("%s %s\n", ok ? "ok   " : "FAIL ", what); bad += !ok; }
static int openFights() { int n = 0; for (int i = 0; i < roadN; i++) n += roadOpen(i); return n; }
int main() {
	saveInit(NULL); static const char F[] = "/shared2/lastlimb3.dat"; printf("a profile has %d bytes\n", (int)sizeof(Profile));
	profileInit(); check("new: fresh, sword and rags, one fight open, blood and sound on", profileFresh() && !profile.gold && profile.set.effects == 8 && profile.set.blood == 2 && profile.armoury.worn[0].weapon == W_SWORD && wareOwned(SL_WEAPON, 0) && openFights() == 1 && roadOpen(0));
	const Profile first = profile;
	/* half-way */
	for (int i = 0; i < 14; i++) { profile.campaign.stars[i] = 1 | (i & 1) << 1; profile.campaign.best[i] = 30 + i; } profile.campaign.begun = 1; profile.campaign.step = 13; goldAdd(345); grant(SL_CHEST, 2); warePut(profile.armoury.worn[0], SL_CHEST, 2); profile.gauntlet.bestWave[0] = 12; profile.challenge.medal[3] = 2; profileSave(); const Profile half = profile;
	memset(&profile, 0, sizeof profile); profileInit(); check("half-way: everything comes back", !profileFresh() && !memcmp(&profile, &half, sizeof half) && regionOpen(3) && !regionOpen(4) && roadStarsAll() == 21);
	/* nothing is written when nothing changed */
	const int i0 = at(F); disk[i0].data[1000] ^= 0; profileSave(); check("no writing without a change", at(F) == i0);
	/* the power goes at any moment while it writes: the last good one or the new one is there */
	bool safe = true; for (int k = 0; k < 6; k++) { profile = half; broke = 99; profile.gold = 1; profileSave(); const u32 was = profile.gold; profile.gold = 1000 + k; broke = k; profileSave(); broke = 99; memset(&profile, 0, sizeof profile); profileInit(); safe &= !profileFresh() && (profile.gold == was || profile.gold == 1000u + k); } check("a power cut while it writes loses nothing old", safe);
	/* everything */
	profile = half; for (int i = 0; i < roadN; i++) { profile.campaign.stars[i] = 7; if (road[i].loot.slot >= 0) grant(road[i].loot.slot, road[i].loot.item); } profile.campaign.flags = 1; goldAdd(5000); profileSave(); const Profile all = profile; memset(&profile, 0, sizeof profile); profileInit(); check("everything won: comes back, all open, all stars", !memcmp(&profile, &all, sizeof all) && openFights() == roadN && roadStarsAll() == 3 * roadN);
	/* a file of the second round, before duels were remembered: the same size, these places empty */
	memset(profile.armoury.duel, 0, sizeof profile.armoury.duel); memset(profile.set.duel, 0, sizeof profile.set.duel); profile.gold = 77; profileSave(); profileInit(); check("an older file: read, duels begin anew", profile.gold == 77 && !profile.set.duel[7]);
	/* broken in one bit, too short, somebody else's */
	Disk &d = disk[at(F)]; const Disk good = d; d.data[500] ^= 4; profileInit(); check("one bit is wrong: a new game, not a wild one", profileFresh() && !memcmp(&profile, &first, sizeof first)); d = good; d.size = 300; profileInit(); check("cut short: a new game", profileFresh()); memset(d.data, 0xff, sizeof d.data); d.size = 1024; profileInit(); check("rubbish: a new game", profileFresh());
	profile.gold = 5; profileSave(); memset(&profile, 0, sizeof profile); profileInit(); check("and it can be saved over that", !profileFresh() && profile.gold == 5);
	/* every fight that can be opened leads on to the next: by winning only what is open, everything opens */
	memset(&profile.campaign, 0, sizeof profile.campaign); int won = 0; for (bool more = true; more;) { more = false; for (int i = 0; i < roadN; i++) if (roadOpen(i) && !roadWon(i)) { profile.campaign.stars[i] = 1; won++; more = true; break; } } check("no dead end on the map", won == roadN);
	/* what is told as a deed can be had */
	bool had = true; for (int i = 0; i < roadN; i++) if (road[i].loot.slot >= 0) { const Loot l = road[i].loot; had &= l.item >= 0 && l.item < wareCount(l.slot) && *wareOf(l.slot, l.item).name; } check("all loot exists", had);
	printf("%d failed\n", bad); return bad > 0;
}
