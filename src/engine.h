// Shared by the Mac and iPhone apps.
#pragma once
#include <array>
#include <map>
#include <cstdint>
#include <cstdio>
#include <string>
#include "os.h"
struct EngineView{int w,h;float l,t,r,b,scale;int below=0;};   // surface size, free area for the game's own panels (pixels), internal resolution factor, plain rows under the picture (the lower half of a half folded phone: only the fight's buttons are drawn there)
struct MapBox{float r,t,w,h,k,x0,y0,x1,y1;};   // the small map: its right and upper edge (surface pixels), the room it may take (points), pixels per point; x0..y1: the room for the whole area once it is opened
void engineMap(const MapBox* b,bool open);   // null: no small map (so from the start). Talk, menus, fights and doors take it away by themselves
int engineMapSeen(float o[4]);   // 0 not on the screen, 1 small, 2 opened; o: where it is (surface pixels: left, top, width, height)
struct EngineInfo{bool world,battle;float camX,camY,fps;int sprites;};
bool engineInit(const char* rom,const char* save,const char* assets,std::string& err);
bool engineState(const char* path,bool write);
int engineTitle();   // straight to the game's own first list (2; Continue, New Game) or its title (1, no saved game yet); 0: did not get there. See title.h
bool engineBegun();   // a game is being played, not only the title or the list
bool engineRomStill();bool engineKeep(const char* path);bool engineBack(const char* path);   // keep this place with the cartridge's saved game; return to it (a game played meanwhile is kept instead)
void engineQuiet();   // before the program ends: scenery still being built in the background must not outlive the data it uses
void engineClose();
// Creatures that really walk, out of the person's own file of Explorers of Sky (steps.h). Import takes the parts out once and keeps them at out; engineMoves uses such a file (null: none)
bool engineMovesImport(const char* nds,const char* out,std::string& err);bool engineMoves(const char* pack);bool engineMovesOn();int engineTestMoves(std::vector<uint32_t>* sheet,int* w,int* h,double* slowest);
void engineStep(uint32_t keys);
int engineAudio(int16_t* out,int maxFrames);
void engineGL();
void engineProfile();        // test helper: prints the time of each drawing stage (HD_PROF=1)
int engineCameraError();   // test helper: 1 when the world would be drawn on the wrong square
void engineQuality(int q);   // 2 full, 1 lighter (phones that run warm), 0 minimal (software renderers)
void engineCalm(bool on);   // every picture is mixed with the ones before it, so that fine things do not flash while the camera moves (on from the start; the checks that compare single pictures switch it off)
void engineLook(bool on);   // the new look of the world (light, water, houses, details; on from the start), or as it was up to build 24. The scenery is built anew
void engineModern(bool on);  // the game's windows in the modern look (on from the start)
// timeOfDay of engineRender: 0 day, 1 evening, 2 night, 4 morning, or 3: time passes, a day in 24 minutes of play (clock.h). The app keeps the place on the clock (0..60) between two visits
void engineClockSet(float minute);float engineClock();int engineClockPart();   // part: 0 morning, 1 day, 2 evening, 3 night
void engineFree(bool on);      // the hero walks freely, wherever the stick points (off from the start). Only squares are known to the game itself, see free.h
void engineStick(float x,float y);   // -1..1, right and down
bool engineFreeNow();         // the stick moves the hero; false: talk, menus, fights, where the arrows count
std::string engineFreeLine();std::string engineFreeFault();void engineFreeAt(float o[4]);int engineTestPics();bool engineTestLean(int x,int y,float sx,float sy);   // tests: x, z, how fast the last frame, 1 while the original leads
void engineTestLeaps(int o[2]);
std::string engineTestLedges();   // the squares of this area, with the ledges
void engineSigns(bool on);   // off: photos of the check without the sign that tells the name of the place
bool engineReport(const char* path);void enginePan(float x,float z);   // what the converter decided for the current area, and what looks doubtful
EngineInfo engineRender(GLuint target,const EngineView& v,int timeOfDay,float zoom,bool classic);

// ---- real-time battles (sandbox) ----
struct RtInput{float mx,my;int move;bool dodge,back,bag,run,go,name;int pick;bool no;};   // stick, move 1..4 (0 none), dodge, call the creature back, open the game's own battle screen (balls, items, switching), run away; go: "Continue" under the list of prizes; name: "Nickname" beside it after a catch; pick: a card touched while the team is laid out to choose from (1 to 6), no: its "Back". There the stick moves the mark, move 1 (the lower button) takes it, move 2 (the right one) goes back
struct RtPadInfo{int phase,team;float go[4],name[4];/* where "Continue" and "Nickname" are, in parts of the picture: left, top, right, bottom; all 0: not there */float stop[4];/* the same for "Stop", while a creature changes its shape (phase 8) */bool choosing;/* the fight stands still, the team is laid out (choose.h) */int cards;float card[6][4],cardBack[4];/* where they are, as with "Continue" */float vis,dodge;bool back;int buzz;bool shows;/* this fight has an opening and a list */struct{char name[16];float r,g,b,cd,cdMax;bool has,act;}mv[4];};   // for an app that draws its own buttons; buzz: 1 light, 2 heavy hit since the last call; team: 0 wild, 1 trainer, 2 trainer and someone to swap in
struct RtLook{float k,plateX,plateY,toastX,toastY;float bx[8],by[8],br[8],fromA[2],fromB[2];int held;};     // where the bars and the buttons go when the app handles the touches (surface pixels, k = pixels per unit). Buttons: 0-3 moves below, right, left, above, 4 dodge, 5 back, 6 flee, 7 bag; from: the places they fly out of; held: one bit each
void engineRtPad(RtPadInfo& o);
void engineRtLook(const RtLook* l);                      // null: the engine draws stick and buttons itself
void engineRealtime(bool on,bool autopilot);             // wild battles take place in the field, in real time
int engineMonSize(int species,float o[3]);   // test: number in the public lists; height in heroes, height and weight as written in the game file
void engineWild(bool creatures,bool companion);   // creatures live in the grass where they can be seen, the first of the team walks along
void engineRtInput(const RtInput& in);
bool engineChoosing();                                   // the team is laid out to swap: only yes, no and directions
void engineTestPace(float p);void engineTestSkill(float s);void engineTestMusic(bool on);void engineTestRound(bool on);void engineTestDay(float p);   // for films: slow motion in a fight; how well the test player plays (0 to 1)
float engineTestFace();bool engineTestBehind();int engineTestLost();   // test: how near a head comes to the camera; pictures in which the original was seen while its screen went dark
bool engineTestBall(bool hide);bool engineTestShelter();void engineTestStand(float*);uint32_t engineTestTune(uint32_t& song);int engineTestShakes();bool engineTestShine();   // test: how often the last ball shook (4: it held; -1: it missed); does the ball give light although it only rocks?
void engineRtSelf(bool on);                              // from the next fight on: the stick moves the creature itself, the trainer stays behind (playas.h)
bool engineRtRoom(float&squares,float&seen,char*who,int n);   // how much room the fight has
void engineRtStop();                                     // drop a fight in progress
void engineDoorways(bool on);                            // through doors without standing still (on from the start)
void engineStarter(bool on);                              // our own way to choose the first creature (on from the start)
bool engineStarting();                                   // the words wait for the creature that comes out; that can be shortened
void engineStarterSkip();                                // enough seen; A and B do the same
int engineTestStarter();                                 // checks: how far choosing the first creature is
void engineHeal(bool on);                                 // our own way to show the healing in a Pokemon Center, and a creature that changes its shape (on from the start)
bool engineHealing();                                    // the team is being healed in a Pokemon Center, and that can still be shortened
bool engineTestEvo(int& hundredths,int& slot,bool& read);   // checks: how long a creature has been changing its shape, whose place in the team, may "Continue" be pressed; false: nobody does
bool engineTestHealSeen(bool on);                        // checks: draw the same moment without the healing, and back
bool engineHealShows();                                  // the healing is to be seen, also while it is being shortened
void engineTestHealBars(int& full,int& hurt);            // checks: how many of those who were hurt are full by now
int engineTestHealMate();                                // checks: during the healing, -1 the companion was not out, 0 it is in its ball, 1 it is seen
int engineTestHeal();                                    // checks: hundredths of a second into the healing, -1 when there is none
void engineHealSkip();                                   // everybody is well at once; A and B do the same
// A finger or the mouse on the game's own windows (touch.h). phase 0 down, 1 moved, 2 up, 3 taken away; x, y: surface pixels from the top left. True: it belongs to a window of the game
bool engineTouch(int phase,float x,float y);
void engineHand(int style);bool engineHandOn();void engineHandScale(float pixelsOfAPoint);void engineHandSafe(float l,float t,float r,float b);void engineHandCam(float l,float t,float r,float b);int engineHandTicks();void engineTestHand(int o[6]);float engineTestHandScale();bool engineTestHandBox(int kind,int i,float o[2]);   // the menus made for a hand (hand.h): 0 off, 1 a sheet, 2 the team and the bag side by side
void engineTestHandMark(int o[2]);   // test: what the mark of the keys stands on, kind and number
int engineTouchKind();                                   // 0 no window, 1 only words (a tap anywhere goes on), 2 a list, 3 a screen of its own
bool engineTouchCanBack();                               // the button "Back" has something to do
void engineTestTouchArea(float o[3]);bool engineTestTouching();bool engineTestSays(const char* words);void engineWheel(float up,float x=-1,float y=-1);bool engineHandSettings();void engineTouchBack();                                  // one step back, for a button of the app
bool engineTalks();                                      // on the map, with words or a list to choose from on the screen
int engineWalking();                                     // 0 one of the game's own screens, 1 on the map but somebody talks or a menu is open, 2 the hero may walk, on foot
bool engineShoes();                                     // the hero has the running shoes: always, from the first step (shoesNow in engine.cpp); HD_NOSHOES=1 as in the original, for a test
float engineRtApart();                                   // tests with HD_APART: the longest time something stood between the two of a fight, since the last call
int engineHall();                                        // the Hall of Fame: -1 not there, 0 to 6 how many have come out, 9 the original writes them down
int engineRtPhase();                                     // -1 not fighting, 0 entering, 1 fighting, 2 won, 3 lost or ran, 4 leaving, 5 and 6 handing over to the game's own screen
void engineTestMon(const char* spec);                     // test helper: "species,level,exp missing to the next level,hp,move,move,.."
void engineTestReport();
bool engineTestTrainer(int n);                           // test: the nearest trainers that still want to fight, 0 = the closest
void engineTestPassage(int o[3]);/* the last door: pictures, frames of the game, is it still going on */void engineTestLife(int o[3]);/* wild creatures: in the picture, all together, and how many appeared or vanished before one's eyes since the last call */uint32_t engineTestSeek();uint32_t engineTestHunt();uint32_t engineTestTalk();int engineTestMate();bool engineTestRoom();int engineTestGround();/* 1: a leader's or a legendary creature's ground lies open */int engineTestBadge();/* which badge has landed in the case since the last question, 1..8, 0 = none */std::string engineTestPrize();/* what was wrong with the last list of prizes, empty = nothing, "none" = there was no list */std::string engineWildLine();std::string engineWildFault();void engineWildCount(int o[4]);std::string engineTestLegend(bool touch);/* "-" or who waits in this area */void engineTestName(const char*);void engineTestHealth(const char*);void engineTestParty(const char* spec);                  // test: "species,level;species,level" added to the party
void engineDuel(const char* mine,const char* foe);       // start a test fight here: "species,level[,move...]"

// ---- the program's own settings (what is in them: settings.h; how they look: deskui.h) and the names of keys ----
#include <vector>
struct DeskRow{std::string text,value;enum Kind{ACTION,SWITCH,CHOICE,STEPS,PLAIN}kind=ACTION;bool on=false;int step=0,steps=0;};   // PLAIN: only to read, cannot be chosen
struct DeskPanel{std::string title,note,help,foot;std::vector<DeskRow> rows;int at=0,most=0;bool solid=false;   // at: the chosen row, -1: the tabs; most: room for that many rows, so that the panel keeps its size; solid: nothing of the game behind it
  struct Tab{const char*name;int sign;};std::vector<Tab> tabs;int tab=0;float in=1,k=0,l=0,t=0,r=0,b=0;};   // in: how far it has come, 0..1; k: pixels per unit (0: by itself); l t r b: the room it may take (pixels, all 0: everything)
struct DeskHit{int row=-1,tab=-1,side=0;bool close=false;};   // side: -1, 1: the arrow before or after a value
enum{DESK_HOME,DESK_PAD,DESK_FIGHT,DESK_WORLD,DESK_PICTURE,DESK_FILES};   // the signs of the tabs
void engineDeskGL(const char* assets);   // enough to draw the settings before a game file is chosen
void engineDeskDraw(GLuint target,int w,int h,const DeskPanel& p);   // over the finished picture
DeskHit engineDeskAt(float x,float y);   // what of the last drawn panel is there
void engineDeskLine(GLuint target,int w,int h,const char* s,float a,bool middle=false,float k=0,float bottom=0);   // a short line: in the corner, or as a message in the middle
void engineDeskBack(GLuint target,int w,int h,float x,float y,float k);   // the button "Back" for fingers and mouse while a window of the game is open; x, y: its left upper corner
void engineDeskHints(const char* const h[8]);   // a name for each button of a fight, in the order of RtLook; null: none

// ---- test tools, Mac only (src/inspect.h, src/check.cpp) ----
#if TARGET_OS_IPHONE && TARGET_OS_SIMULATOR
void engineTestWild();                                   // LB_WILD, in the simulated phone only: a real wild creature comes, if the hero stands in tall grass
#endif
#if !TARGET_OS_IPHONE
#include <vector>
struct InspSpr{int slot,id,who,w,h;float up,wx,wz,sx,sy;int full,vis,occKind,occX,occY;uint32_t cb;int y2,cls,hop;uint32_t key=0;int low=0,sunk=0,sunkX=0,sunkY=0;};   // one drawn character piece: height above the floor, place in the world, place on screen (0..1), dots it should show, dots it shows, what covers it most
void engineOrigin(int& x,int& y);   // where the present area begins on the map of the whole world
std::string engineWhy();
bool engineRtFoe(float& x,float& z);   // where the other creature stands; true while the hero has to look at it
float engineRtHigh();   // where in the picture the hero's feet are, from the top, 0 to 1
int engineRtPic();   // which of the hero's own pictures is drawn in a real-time fight
bool engineRtHero(float& x,float& z,int& dir,bool& stay);   // a real-time fight: where the hero is, which way they look, whether the walk goes on from there
int engineLate();   // pieces of scenery that had to be built at the last moment
bool engineProbe(int w,int h,std::vector<float>& P,std::vector<uint8_t>& Q);   // for every dot of the picture: place in the world and kind; colour and shadow
void engineFolk(std::vector<InspSpr>& out);   // everybody as last drawn: key, place, and in vis for how many frames the original has let them stand on one square
bool engineInspect(int w,int h,std::vector<InspSpr>& out,std::vector<uint8_t>* ids=nullptr);
bool engineRtChoosing();   // the team is laid out to choose from
float engineRtSum();   // changes as soon as anything in the fight moves
int engineRtFighter();   // which of the team stands in the real-time fight, -1: none
int engineBalance(const char* what);   // thousands of fights without a picture, one line each (balance.h)
int engineTestNewcomers();void engineTestNight(bool night,bool onlyNewcomers);   // assets/newcomers.txt against the game; evening and night for the lists
uint32_t engineRead(uint32_t a,int size);void engineWrite(uint32_t a,int size,uint32_t v);uint32_t engineCall(uint32_t fn,uint32_t a=0,uint32_t b=0,uint32_t c=0);
int engineKindAt(int x,int y);const char* engineKindName(int k);float engineElevAt(int x,int y);int engineBuilds();float engineLight();const uint32_t* enginePicture();   // the original picture, 256 dots a row
void engineDumpArea(FILE* f);void engineDumpHouses(FILE* f);void engineStray(int w,int h,std::map<std::pair<int,int>,std::array<float,3>>& out,std::map<std::pair<int,int>,std::array<float,3>>& back);void engineDumpGeo(FILE* f);void engineView(float* m);void engineNobody(bool on);void engineMapPicture(std::vector<uint32_t>& o,int& w,int& h);const uint32_t* engineHud();
#endif
