#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/clock.h>
#include <gint/usb.h>
#include <gint/usb-ff-bulk.h>
#include <gint/defs/timeout.h>
#include <gint/gint.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "keys.h"
#include "tasks.h"
#include "phrases.h"

#define QCAP 2048
#define ACAP 8192
#define COLS 46
#define ROWS 11
#define MAXLINES 256

static char question[QCAP] = "";
static char answer[ACAP] = "";
static char latest_answer[ACAP] = "";
static char lines[MAXLINES][COLS*4+1];
static int nlines, top, cursor;
static unsigned request_id;
typedef enum { COMPOSE, RESPONSE, HISTORY, HELP, RECORDING, DRAFT, ERROR_SCREEN, THINKING, TASK_FIELD, TASK_RESULT, TASK_REVIEW, PHRASES } screen_t;
static screen_t screen=COMPOSE, history_return=RESPONSE;
static bool letters, shifted, waiting, connected, usb_started;
static char status[64] = "USB: waiting for Mac";
static bool dirty = true;
static bool capture_pending;
static bool voice_active, has_chat;
static unsigned voice_id;
static unsigned history_id;
static int history_offset,history_total,error_kind;
extern font_t const font_math;
static char incoming[ACAP+64];
static bool task_active,menu_active;
static task_id current_task;
static int field_index;
static char field_values[TASK_FIELDS][TASK_VALUE];
static char saved_question[QCAP];
static int saved_cursor;
static bool saved_letters;
static screen_t task_return;
static bool voice_in_field;
#define PHRASE_ROWS 5
static char phrase_query[36];
static int phrase_matches[PHRASE_LIMIT],phrase_total,phrase_selected,phrase_top;
static bool phrase_letters;

static const char *help_text[] = {
    "ELECTROLYSIS BASICS\n"
    "Electrolysis: electricity decomposes an ionic compound that is molten or dissolved (the ions must be free to move).\n"
    "Cathode = negative electrode: positive ions gain electrons -> REDUCTION.\n"
    "Anode = positive electrode: negative ions lose electrons -> OXIDATION.\n"
    "PANIC: Positive Anode, Negative Is Cathode.\n"
    "OIL RIG: Oxidation Is Loss, Reduction Is Gain (of electrons).\n"
    "Electrons flow in the wire; ions carry the charge in the electrolyte.\n"
    "Inert electrodes: graphite (carbon) or platinum.\n"
    "Molten binary compound: metal at the cathode, non-metal at the anode.\n"
    "Molten PbBr2: cathode Pb2+ + 2e- -> Pb(l)\n"
    "anode 2Br- -> Br2(g) + 2e-\n"
    "Seen: silvery lead at the cathode, red-brown bromine vapour at the anode.",
    "AQUEOUS: WHICH ION IS DISCHARGED?\n"
    "Water also gives H+ and OH- ions.\n"
    "CATHODE: the metal if it is LESS reactive than hydrogen (Cu, Ag); otherwise hydrogen gas.\n"
    "2H+(aq) + 2e- -> H2(g)\n"
    "ANODE (inert): halogen if the halide is concentrated (Cl2, Br2, I2); otherwise oxygen.\n"
    "4OH-(aq) -> O2(g) + 2H2O(l) + 4e-\n"
    "Sulfate and nitrate are not discharged -> oxygen.\n"
    "Dilute NaCl(aq): H2 and O2. Concentrated: H2 and Cl2, NaOH left.\n"
    "CuSO4(aq), inert electrodes: Cu at cathode, O2 at anode; blue colour fades, solution becomes acidic (H2SO4).\n"
    "CuSO4(aq), copper anode: anode dissolves, Cu -> Cu2+ + 2e-; colour stays blue.\n"
    "Dilute H2SO4: H2 at cathode, O2 at anode, volume ratio 2:1.",
    "COMMON HALF-EQUATIONS\n"
    "Cathode (reduction):\n"
    "Cu2+ + 2e- -> Cu\n"
    "Ag+ + e- -> Ag\n"
    "Pb2+ + 2e- -> Pb\n"
    "Al3+ + 3e- -> Al\n"
    "Na+ + e- -> Na (molten only)\n"
    "2H+ + 2e- -> H2\n"
    "Anode (oxidation):\n"
    "2Cl- -> Cl2 + 2e-\n"
    "2Br- -> Br2 + 2e-\n"
    "2I- -> I2 + 2e-\n"
    "4OH- -> O2 + 2H2O + 4e-\n"
    "2O2- -> O2 + 4e- (molten oxide)\n"
    "Cu -> Cu2+ + 2e- (copper anode)\n"
    "Check: atoms AND charges balance on both sides.",
    "INDUSTRIAL ELECTROLYSIS\n"
    "ALUMINIUM: Al2O3 from bauxite dissolved in molten cryolite. Cryolite lowers the operating temperature (about 950 C, not over 2000 C), saving energy.\n"
    "Cathode: Al3+ + 3e- -> Al(l)\n"
    "Anode (graphite): 2O2- -> O2 + 4e-\n"
    "Oxygen reacts with the hot carbon anode to make CO2, so anodes are replaced.\n"
    "BRINE (conc NaCl(aq)): H2 at cathode, Cl2 at anode, NaOH(aq) left.\n"
    "COPPER REFINING: impure copper anode, pure copper cathode, CuSO4(aq) electrolyte.\n"
    "Anode Cu -> Cu2+ + 2e-; cathode Cu2+ + 2e- -> Cu. Impurities fall as anode sludge.\n"
    "ELECTROPLATING: object = cathode, plating metal = anode, electrolyte contains ions of the plating metal (silver: AgNO3(aq)).\n"
    "Reasons: appearance, resistance to corrosion.",
    "REDOX AND OXIDATION NUMBERS\n"
    "Oxidation: loss of electrons, gain of oxygen, oxidation number increases.\n"
    "Reduction: gain of electrons, loss of oxygen, oxidation number decreases.\n"
    "Oxidising agent is itself reduced. Reducing agent is itself oxidised.\n"
    "Rules: element = 0; simple ion = its charge; O = -2 (peroxide -1); H = +1 (metal hydride -1); group 1 = +1; group 2 = +2; F = -1.\n"
    "Sum = 0 in a compound; sum = charge in an ion.\n"
    "MnO4-: Mn + 4(-2) = -1 -> Mn = +7.\n"
    "Cr2O7 2-: 2Cr + 7(-2) = -2 -> Cr = +6.\n"
    "Iron(III) means Fe is +3.\n"
    "Spectator ions are unchanged on both sides; leave them out of ionic equations.",
    "CHEMLINK HELP\n"
    "F1 or EXE: send question to Mac.\n"
    "ALPHA or F2: toggle abc / 123.\n"
    "SHIFT: yellow key functions.\n"
    "Letters use the red A-Z key labels.\n"
    "F6: Mac microphone / stop.\n"
    "F5: symbols -> e- (aq) (s) (l) (g), space.\n"
    "Write or dictate the WHOLE question; no task type selection needed.\n"
    "F3: chat history. F4: searchable phrase list.\n"
    "OPTN: chat menu; optional forms and revision notes.\n"
    "DEL: delete before cursor. Left/right: move cursor.\n"
    "AC: clear input. F1 on an answer: reply in the same chat.\n"
    "F2/F3 on an answer: choose option 1/2. F4: history.\n"
    "OPTN -> New chat starts another task.\n"
    "Answers: up/down scroll, F5/F6 page.\n"
    "Write formulae as CuSO4, H2O; charges after the formula: Cu2+, Fe3+, SO4 2-.\n"
    "Electron: e-. Arrow: ->.\n"
    "Mac must run Chem Link and have internet. Quit Math Link on the Mac first.\n"
    "USB Flash is for installation; exit it before launching ChemLink.\n"
    "AI can make mistakes. Check equations, charges and state symbols.",
    "BALANCING REDOX EQUATIONS\n"
    "1. Split into oxidation and reduction half-equations.\n"
    "2. Balance atoms other than O and H.\n"
    "3. Acidic: add H2O to balance O, then H+ to balance H.\n"
    "4. Add electrons to balance the charge.\n"
    "5. Multiply so the electrons are equal; add and cancel.\n"
    "Alkaline: balance as acidic, then add OH- to both sides to turn H+ into H2O.\n"
    "Example:\n"
    "MnO4- + 8H+ + 5e- -> Mn2+ + 4H2O\n"
    "Fe2+ -> Fe3+ + e-   (times 5)\n"
    "MnO4- + 8H+ + 5Fe2+ -> Mn2+ + 5Fe3+ + 4H2O\n"
    "Check charge: left +17, right +17.",
    "ELECTROLYSIS CALCULATIONS\n"
    "Charge Q = I x t (coulombs = amps x seconds). Convert minutes and hours to seconds.\n"
    "Moles of electrons = Q / F, F = 96500 C/mol.\n"
    "Use the half-equation: Cu2+ + 2e- -> Cu, so mol Cu = mol e- / 2.\n"
    "Mass = moles x Ar (or Mr). Gas volume at RTP = moles x 24 dm3.\n"
    "Example: 2.00 A for 30 min, copper deposited.\n"
    "Q = 2.00 x 1800 = 3600 C\n"
    "mol e- = 3600 / 96500 = 0.0373\n"
    "mol Cu = 0.0373 / 2 = 0.0187\n"
    "mass = 0.0187 x 63.5 = 1.18 g\n"
    "Same charge: 2 mol e- give 1 mol Cu, 1 mol Cl2, 1 mol H2 or 0.5 mol O2.",
    "TESTS AND OBSERVATIONS\n"
    "Hydrogen: lighted splint -> squeaky pop.\n"
    "Oxygen: relights a glowing splint.\n"
    "Chlorine: pale green gas; bleaches damp litmus paper (blue litmus may turn red first).\n"
    "Bromine: red-brown. Iodine in solution: brown.\n"
    "Copper deposited: pink-brown solid on the cathode.\n"
    "Cu2+ used up: blue colour fades.\n"
    "Bubbles (effervescence) at an electrode: a gas is formed.\n"
    "Universal indicator: H+ formed -> acidic (red); OH- formed -> alkaline (blue/purple).\n"
    "Brine: the solution becomes alkaline (NaOH).",
    "DISPLACEMENT AND REACTIVITY\n"
    "A more reactive metal displaces a less reactive metal from a solution of its salt.\n"
    "Series: K, Na, Ca, Mg, Al, (C), Zn, Fe, Pb, (H), Cu, Ag, Au.\n"
    "Zn + CuSO4 -> ZnSO4 + Cu\n"
    "Ionic: Zn + Cu2+ -> Zn2+ + Cu\n"
    "Zn is oxidised (reducing agent); Cu2+ is reduced (oxidising agent). Sulfate is a spectator ion.\n"
    "Seen: blue colour fades, pink-brown copper forms, the mixture warms up.\n"
    "Halogens: Cl2 > Br2 > I2 as oxidising agents.\n"
    "Cl2 + 2Br- -> 2Cl- + Br2 (orange solution)\n"
    "Br2 + 2I- -> 2Br- + I2 (brown solution)\n"
    "A less reactive element does not react."
};

static int char_bytes(const char *s)
{
    unsigned char c=*s;
    if(!c) return 0;
    if(c<0x80) return 1;
    if(c<0xe0) return 2;
    if(c<0xf0) return 3;
    return 4;
}

static int previous_char(const char *s,int p)
{
    if(p<=0) return 0;
    p--;
    while(p>0 && ((unsigned char)s[p]&0xc0)==0x80) p--;
    return p;
}

static int byte_offset(const char *s,int count)
{
    int p=0;
    while(s[p] && count-->0) p+=char_bytes(s+p);
    return p;
}

static int char_count(const char *s,int bytes)
{
    int n=0,p=0;
    while(s[p] && p<bytes) {p+=char_bytes(s+p); n++;}
    return n;
}

static void wrap_text(const char *s)
{
    nlines=0; top=0;
    while(*s && nlines<MAXLINES) {
        int n=0,chars=0;
        while(s[n] && s[n]!='\n' && chars<COLS) {n+=char_bytes(s+n); chars++;}
        if(chars==COLS && s[n] && s[n]!='\n') {
            int cut=n;
            while(cut>n/2 && s[cut]!=' ') cut=previous_char(s,cut);
            if(cut>n/2) n=cut;
        }
        memcpy(lines[nlines],s,n); lines[nlines][n]=0; nlines++;
        s+=n;
        if(*s=='\n') s++;
        else if(*s==' ') s++;
    }
    if(!nlines) {lines[0][0]=0; nlines=1;}
}

static void receive(void);
static void chat_menu(void);
static void topics(void);
static void next_field(bool skip);
static void edit_task(void);
static void cancel_task(void);
static void load_field(void);

static void show_text(screen_t mode,const char *text)
{
    if(text!=answer) {strncpy(answer,text,ACAP-1);answer[ACAP-1]=0;}
    wrap_text(answer);screen=mode;dirty=true;
}
static void show_error(int kind,const char *text)
{
    error_kind=kind;waiting=false;show_text(ERROR_SCREEN,text);
}
static void begin_reply(void)
{
    question[0]=0;cursor=0;shifted=false;screen=COMPOSE;dirty=true;
}
static void insert(const char *text)
{
    int n=strlen(text),old=strlen(question),limit=screen==TASK_FIELD?TASK_VALUE:QCAP;
    if(n+old>=limit) {strcpy(status,screen==TASK_FIELD?"Field full (239 bytes)":"Input full (2047 bytes)");dirty=true;return;}
    memmove(question+cursor+n,question+cursor,old-cursor+1);
    memcpy(question+cursor,text,n);cursor+=n;dirty=true;
}
static void header(const char *title)
{
    dclear(C_WHITE);drect(0,0,DWIDTH-1,23,C_RGB(2,7,13));dtext(7,5,C_WHITE,title);
}
static void draw(void)
{
    if(screen==PHRASES){
        char title[64],query[64],preview[160];
        snprintf(title,sizeof title,"Phrases - %d found [%s]",phrase_total,phrase_letters?"abc":"123");header(title);
        snprintf(query,sizeof query,"Search: %s_",phrase_query);dtext(7,29,C_BLACK,query);
        if(!phrase_total){dtext(7,65,C_BLACK,"No matching phrases.");dtext(7,85,C_BLACK,"Try: line, inv, fg, domain, round");}
        for(int row=0;row<PHRASE_ROWS&&phrase_top+row<phrase_total;row++){
            int at=phrase_top+row;
            if(at==phrase_selected)drect(4,50+row*20,DWIDTH-5,68+row*20,C_RGB(24,27,31));
            const char *label=phrases[phrase_matches[at]].label;
            char visible[COLS+1];
            if(strlen(label)>COLS)snprintf(visible,sizeof visible,"%.43s...",label);
            else snprintf(visible,sizeof visible,"%s",label);
            dtext(9,53+row*20,C_BLACK,visible);
        }
        if(phrase_total){
            snprintf(preview,sizeof preview,"Insert: %s",phrases[phrase_matches[phrase_selected]].text);
            int cut=strlen(preview);
            if(cut>COLS){cut=COLS;while(cut>COLS/2&&preview[cut]!=' ')cut--;}
            char first[COLS+1];memcpy(first,preview,cut);first[cut]=0;
            dtext(7,153,C_RGB(0,8,18),first);
            const char *rest=preview+cut;while(*rest==' ')rest++;
            if(*rest)dtext(7,167,C_RGB(0,8,18),rest);
        }
        dtext(7,191,C_BLACK,"F1/EXE insert  UP/DOWN choose");
        dtext(7,207,C_BLACK,"F2 abc/123 F3 clear F4 help EXIT back");
    } else if(screen==COMPOSE || screen==TASK_FIELD) {
        char title[60];snprintf(title,sizeof title,"ChemLink - %s%s",letters?"abc":"123",shifted?"  SHIFT":"");
        if(screen==TASK_FIELD)snprintf(title,sizeof title,"%d/%d %.27s [%s%s]",field_index+1,tasks[current_task].count,tasks[current_task].fields[field_index],letters?"abc":"123",shifted?" SHIFT":"");
        header(title);
        dtext(7,29,connected?C_RGB(0,16,3):C_BLACK,status);
        int cc=char_count(question,cursor);
        int start=(cc/(COLS-1)>6?(cc/(COLS-1)-6)*(COLS-1):0);
        for(int row=0;row<7;row++) {
            char text[COLS*4+1];int p=byte_offset(question,start+row*(COLS-1));
            int n=byte_offset(question+p,COLS-1);
            memcpy(text,question+p,n);text[n]=0;dtext(7,49+17*row,C_BLACK,text);
        }
        int pos=cc-start;
        dtext(7+8*(pos%(COLS-1)),61+17*(pos/(COLS-1)),C_RGB(0,8,22),"_");
        if(screen==TASK_FIELD){
            dtext(7,177,C_BLACK,"F1/EXE next  F2 abc  F3 back");
            dtext(7,194,C_BLACK,(tasks[current_task].optional&(1u<<field_index))?"F4 skip  F5 symbols  F6 MIC":"F5 symbols  F6 MIC  EXIT cancel");
            dtext(7,210,C_BLACK,"SHIFT yellow functions  AC clear");
        } else {
            dtext(7,177,C_BLACK,"F1 send  F2 abc  F3 history");
            dtext(7,194,C_BLACK,"F4 PHRASES  F5 symbols  F6 MIC");
            dtext(7,210,C_BLACK,"Whole question here; F1 send; MENU quit");
        }
    } else {
        const char *title=screen==HISTORY?"Chat history":screen==DRAFT?"Voice draft - check before sending":
            screen==RECORDING?"Mac microphone":screen==THINKING?"ChemLink - thinking":
            screen==ERROR_SCREEN?"ChemLink - request not completed":screen==HELP?"Offline revision":screen==TASK_RESULT?"Offline result - scroll for working":screen==TASK_REVIEW?"Check task - F1 sends to Mac":"ChemLink - answer / clarification";
        header(title);
        for(int i=0;i<ROWS && i+top<nlines;i++) dtext(7,30+14*i,C_BLACK,lines[top+i]);
        dline(0,187,DWIDTH-1,187,C_RGB(20,20,20));
        if(screen==HISTORY) {
            int end=history_offset+ROWS;if(end>history_total)end=history_total;
            dprint(7,191,C_BLACK,"%d-%d / %d  UP/DOWN scroll",history_offset+1,end,history_total);
            dtext(7,207,C_BLACK,"F1 reply  EXIT back  F5/F6 pages");
        } else {
            dprint(7,191,C_BLACK,"%d-%d / %d",top+1,top+ROWS<nlines?top+ROWS:nlines,nlines);
            if(screen==RESPONSE) dtext(7,207,C_BLACK,"F1 reply F2=1 F3=2 F4 chat F5/F6 page");
            else if(screen==DRAFT) dtext(7,207,C_BLACK,voice_in_field?"F1 use field F2 edit F6 retry L/R page":"F1 send F2 edit F6 retry LEFT/RIGHT page");
            else if(screen==RECORDING) dtext(7,207,C_BLACK,"F6/EXE stop recording  EXIT cancel");
            else if(screen==THINKING) dtext(7,207,C_BLACK,"F1 write  F4 cancel  OPTN chat menu");
            else if(screen==ERROR_SCREEN) dtext(7,207,C_BLACK,"F1 retry  EXIT edit  F4 history");
            else if(screen==TASK_RESULT||screen==TASK_REVIEW) dtext(7,207,C_BLACK,"F1 ask Mac F2 edit F4 topics EXIT draft");
            else dtext(7,207,C_BLACK,"EXIT back  UP/DOWN scroll  F5/F6 page");
        }
    }
    dupdate();dirty=false;
}
static bool send_message(const char *kind,const char *text)
{
    if(!connected && strcmp(kind,"hello"))return false;
    if(!usb_is_open())return false;
    usb_fxlink_header_t h;usb_fxlink_fill_header(&h,"chemlink",kind,strlen(text));
    int pipe=usb_ff_bulk_output();timeout_t timeout=timeout_make_ms(2000);
    if(usb_write_sync_timeout(pipe,&h,sizeof h,false,&timeout)<0)return false;
    if(strlen(text) && usb_write_sync_timeout(pipe,text,strlen(text),false,&timeout)<0)return false;
    return usb_commit_sync_timeout(pipe,&timeout)>=0;
}
static void ask_model(bool retry)
{
    if(waiting) {strcpy(status,"Wait for the current answer; OPTN can cancel");dirty=true;return;}
    if(!retry && !question[0]) {strcpy(status,"Type or dictate a reply first");dirty=true;return;}
    if(!connected) {show_error(3,"Mac is disconnected. Keep your draft, reconnect USB, then retry.");return;}
    char payload[QCAP+32];request_id++;
    snprintf(payload,sizeof payload,"%u|%s",request_id,retry?"":question);
    if(!send_message(retry?"retry":"question",payload)) {
        connected=false;show_error(3,"Could not send. Reconnect USB; your input is still here.");return;
    }
    waiting=true;show_text(THINKING,"Thinking on Mac...\n\nYour reply uses the preceding conversation.\nThe answer will be saved if USB disconnects.\n\nF4 cancels the request.");
}
static void show_latest(void)
{
    if(latest_answer[0])show_text(RESPONSE,latest_answer);
    else {screen=COMPOSE;dirty=true;}
}
static void request_history(int offset,bool opening)
{
    if(!connected) {show_error(3,"Reconnect the Mac to read saved chat history. The latest answer remains available with EXIT.");return;}
    if(opening)history_return=screen;
    char payload[64];history_id++;
    snprintf(payload,sizeof payload,"%u|%d",history_id,offset);
    if(send_message("history",payload)) {
        if(opening)show_text(HISTORY,"Loading saved chat...");
    } else {strcpy(status,"History is saved on Mac; reconnect USB");dirty=true;}
}
static void cache_response(const char *text)
{
    strncpy(latest_answer,text,ACAP-1);latest_answer[ACAP-1]=0;
    waiting=false;has_chat=true;
    if(screen!=TASK_FIELD)strcpy(status,"Reply ready - EXIT reads; F3 history");
    if(screen==HISTORY)request_history(history_offset,false);
    else if(!task_active && !menu_active && screen!=PHRASES && screen!=HELP && screen!=RECORDING && screen!=DRAFT && !(screen==COMPOSE && question[0])) {
        question[0]=0;cursor=0;show_latest();
    }
    dirty=true;
}
static void start_voice(void)
{
    if(screen==TASK_FIELD){
        if(waiting||!connected){strcpy(status,waiting?"Wait for answer; type this field meanwhile":"Connect Mac for voice, or type the field");dirty=true;return;}
        if(strlen(question)>=TASK_VALUE){strcpy(status,"Shorten this field to 239 bytes first");dirty=true;return;}
        strcpy(field_values[field_index],question);voice_in_field=true;
    } else if(screen==COMPOSE)voice_in_field=false;
    if(waiting){show_text(HELP,"Wait for the current answer or cancel it in OPTN first.");return;}
    if(!connected){show_error(3,"Open Chem Link on Mac and connect USB first.");return;}
    char id[24];voice_id++;snprintf(id,sizeof id,"%u",voice_id);
    if(!send_message("voice_start",id)){show_error(2,"Could not contact the Mac microphone.");return;}
    voice_active=true;show_text(RECORDING,"Starting Mac microphone...\n\nAllow the microphone and speech recognition prompts on Mac if shown.\nWait for RECORDING before speaking.\n\nF6 or EXE stops. EXIT cancels.");
}
static void stop_voice(bool cancel)
{
    char id[24];snprintf(id,sizeof id,"%u",voice_id);
    send_message(cancel?"voice_cancel":"voice_stop",id);
    if(cancel){voice_active=false;voice_id++;if(voice_in_field)load_field();else screen=COMPOSE;dirty=true;}
    else show_text(RECORDING,"Finishing transcription on Mac...\n\nRead the draft before sending it. It will continue the same chat.");
}
static void receive(void)
{
    usb_fxlink_header_t h;if(!usb_fxlink_handle_messages(&h))return;
    if(strncmp(h.application,"chemlink",16)||h.size>=sizeof incoming){usb_fxlink_drop_transaction();return;}
    unsigned got=0;timeout_t timeout=timeout_make_ms(3000);
    while(got<h.size){int n=usb_read_sync_timeout(usb_ff_bulk_input(),incoming+got,h.size-got,false,&timeout);if(n<=0)return;got+=n;}
    incoming[got]=0;
    if(!strncmp(h.type,"ready",16)){connected=true;if(screen!=TASK_FIELD)strcpy(status,"Mac connected - chat ready");dirty=true;}
    else if(!strncmp(h.type,"capture",16))capture_pending=true;
    else if(!strncmp(h.type,"reset",16)){
        waiting=false;has_chat=false;voice_active=false;voice_id++;task_active=false;voice_in_field=false;
        latest_answer[0]=0;history_total=0;begin_reply();strcpy(status,"New chat - previous chat saved on Mac");
    } else if(!strncmp(h.type,"draft",16)){
        if(!question[0] && strlen(incoming)<QCAP && screen==COMPOSE&&!task_active){strcpy(question,incoming);cursor=strlen(question);dirty=true;}
    } else if(!strncmp(h.type,"state",16)){
        char *a=strchr(incoming,'|');if(!a)return;char *b=strchr(a+1,'|');if(!b)return;
        int mode=atoi(a+1);has_chat=atoi(incoming)>0||mode>=2;
        if(mode==1)cache_response(b+1);
        else if(mode==2){waiting=true;if(!task_active&&!menu_active&&screen!=PHRASES&&screen!=RECORDING&&screen!=DRAFT&&screen!=HISTORY&&screen!=HELP)show_text(THINKING,b+1);}
        else if(mode==3){waiting=false;if(!task_active&&!menu_active&&screen!=PHRASES&&screen!=RECORDING&&screen!=DRAFT)show_error(1,b+1);}
        else {waiting=false;if(screen!=TASK_FIELD)strcpy(status,"Connected - new chat ready");dirty=true;}
    } else if(!strncmp(h.type,"history",16)){
        char *a=strchr(incoming,'|');if(!a)return;char *b=strchr(a+1,'|');if(!b)return;char *c=strchr(b+1,'|');if(!c)return;
        if((unsigned)strtoul(incoming,NULL,10)!=history_id||screen!=HISTORY)return;
        history_offset=atoi(a+1);history_total=atoi(b+1);show_text(HISTORY,c+1);
    } else if(!strncmp(h.type,"transcript",16)||!strncmp(h.type,"voice_status",16)||!strncmp(h.type,"voice_error",16)){
        char *p=strchr(incoming,'|');if(!p||(unsigned)strtoul(incoming,NULL,10)!=voice_id)return;
        if(!strncmp(h.type,"transcript",16)){
            if(strlen(p+1)>=(voice_in_field?TASK_VALUE:QCAP)){voice_active=false;show_error(2,"Draft too long. Dictate a shorter field or reply.");return;}
            strcpy(question,p+1);cursor=strlen(question);voice_active=false;
            snprintf(answer,sizeof answer,"%s\n\n%s\n\n%s\nF2: edit. F6: record again.",voice_in_field?"CHECK FIELD:":"CHECK REPLY:",question,voice_in_field?"F1/EXE: use this field (not sent to model).":"F1/EXE: confirm and send in this chat.");show_text(DRAFT,answer);
        } else if(!strncmp(h.type,"voice_error",16)){voice_active=false;show_error(2,p+1);}
        else if(voice_active)show_text(RECORDING,p+1);
    } else if(!strncmp(h.type,"answer",16)||!strncmp(h.type,"progress",16)||!strncmp(h.type,"error",16)){
        char *p=strchr(incoming,'|');if(!p||(unsigned)strtoul(incoming,NULL,10)!=request_id)return;
        if(!strncmp(h.type,"answer",16)){
            if(screen==THINKING||screen==ERROR_SCREEN){question[0]=0;cursor=0;}
            cache_response(p+1);
        } else if(!strncmp(h.type,"error",16)){waiting=false;if(!task_active&&!menu_active&&screen!=PHRASES)show_error(1,p+1);}
        else if(waiting&&!task_active&&!menu_active&&screen!=PHRASES&&screen!=COMPOSE&&screen!=HISTORY)show_text(THINKING,p+1);
    }
}
static int choose(const char *title,const char **items,int count)
{
    int selected=0;bool previous_menu=menu_active;menu_active=true;
    for(;;){
        header(title);
        for(int i=0;i<count;i++){
            if(i==selected)drect(4,30+i*22,DWIDTH-5,49+i*22,C_RGB(24,27,31));
            dtext(9,33+i*22,C_BLACK,items[i]);
        }
        dtext(7,205,C_BLACK,"UP/DOWN choose EXE select EXIT back");dupdate();
        if(usb_started&&usb_is_open())receive();
        key_event_t event=pollevent();
        if(event.type==KEYEV_DOWN){
            if(event.key==KEY_EXIT||event.key==KEY_MENU){dirty=true;menu_active=previous_menu;return -1;}
            if(event.key==KEY_UP)selected=(selected+count-1)%count;
            if(event.key==KEY_DOWN)selected=(selected+1)%count;
            if(event.key==KEY_EXE){dirty=true;menu_active=previous_menu;return selected;}
        }
        sleep_ms(10);
    }
}
static void load_field(void)
{
    strcpy(question,field_values[field_index]);cursor=strlen(question);
    shifted=false;letters=false;screen=TASK_FIELD;
    snprintf(status,sizeof status,"%s",tasks[current_task].hints[field_index]);dirty=true;
}
static void cancel_task(void)
{
    task_active=false;voice_in_field=false;strcpy(question,saved_question);cursor=saved_cursor;letters=saved_letters;shifted=false;
    if(task_return==RESPONSE)show_latest();else {screen=COMPOSE;dirty=true;}
    strcpy(status,connected?"Mac connected - form cancelled":"Form cancelled - draft kept");
}
static void next_field(bool skip)
{
    const task_info *t=&tasks[current_task];
    if(skip){if(!(t->optional&(1u<<field_index)))return;question[0]=0;}
    if(!question[0]&&!(t->optional&(1u<<field_index))){strcpy(status,"Enter a value first; EXIT cancels");dirty=true;return;}
    if(strlen(question)>=TASK_VALUE){strcpy(status,"Field too long: maximum 239 bytes");dirty=true;return;}
    if(t->numeric&&!task_number_valid(question)){strcpy(status,"Use number/fraction: -2, 0.5, 1/3 (not 1/0)");dirty=true;return;}
    strcpy(field_values[field_index],question);
    if(++field_index<t->count){load_field();return;}
    if(!task_prompt(current_task,field_values,question,QCAP)){
        field_index=t->count-1;load_field();strcpy(status,"Task too long; shorten a field");return;
    }
    cursor=strlen(question);
    int result=task_calculate(current_task,field_values,answer,ACAP);
    if(result)show_text(TASK_RESULT,answer);else show_text(TASK_REVIEW,question);
}
static void edit_task(void) { field_index=0;load_field(); }
static void start_task(task_id id)
{
    if(!task_active){strcpy(saved_question,question);saved_cursor=cursor;saved_letters=letters;task_return=screen;}
    task_active=true;voice_in_field=false;current_task=id;memset(field_values,0,sizeof field_values);edit_task();
}
static void help(void);
static void revision_text(int i) { task_active=false;show_text(HELP,help_text[i]); }
static void how_to_ask(void)
{
    show_text(HELP,
        "TYPE OR DICTATE THE WHOLE QUESTION\n\n"
        "F4 in input: phrases. Type elec, half, redox or ox to search; EXE inserts.\n"
        "No need to choose a topic.\n"
        "Tell the Mac model what is given and what to find.\n\n"
        "Examples:\n"
        "electrolysis of CuSO4(aq), graphite\n"
        "products molten PbBr2\n"
        "half equation Cl- at anode\n"
        "ox number of Mn in MnO4-\n"
        "redox Zn + Cu2+ -> Zn2+ + Cu\n"
        "balance MnO4- + Fe2+ acidic\n"
        "2.0 A, 30 min, CuSO4: mass of Cu\n\n"
        "Charges after the formula: Cu2+, SO4 2-.\n"
        "F5: -> e- (aq) (s) (l) (g).\n\n"
        "F6: dictate using the Mac microphone.\n"
        "Check the draft; F1 confirms and sends.\n\n"
        "WRITE ON PAPER is the written answer.\n"
        "EXPLANATION gives the reasoning below it.\n\n"
        "If asked 1) or 2), F2 picks 1; F3 picks 2.\n"
        "F1 on the answer writes a follow-up.\n"
        "Optional forms: OPTN -> Question forms.\n"
        "EXIT returns to your draft.");
}
static void topics(void)
{
    const char *groups[]={"Electrolysis: products / half-equations","Electroplating / industry","Electrolysis calculations","Oxidation numbers / redox agents","Balancing / ionic equations","Displacement reactions","Revision notes / controls"};
    int group=choose("Electrolysis and redox - choose a form",groups,7),i;
    if(group<0)return;
    if(group==0){
        const char *items[]={"Products at each electrode","Half-equation at an electrode","Observations and gas tests"};
        i=choose("Electrolysis",items,3);
        if(i>=0)start_task(i==0?T_PRODUCTS:i==1?T_HALF:T_OBSERVE);
    } else if(group==1){
        const char *items[]={"Electroplating / purifying copper","Aluminium, brine, copper refining"};
        i=choose("Applications",items,2);if(i>=0)start_task(i?T_INDUSTRY:T_PLATING);
    } else if(group==2)start_task(T_FARADAY);
    else if(group==3){
        const char *items[]={"Oxidation number of an element","Oxidised / reduced / agents"};
        i=choose("Redox",items,2);if(i>=0)start_task(i?T_REDOX_ID:T_OXNUM);
    } else if(group==4){
        const char *items[]={"Balance using half-equations","Ionic equation / spectator ions"};
        i=choose("Equations",items,2);if(i>=0)start_task(i?T_IONIC:T_BALANCE);
    } else if(group==5)start_task(T_DISPLACE);
    else help();
}
static void chat_menu(void)
{
    const char *items[]={"Chat history","Write a reply","New chat","Question forms (optional)","Retry unfinished request","Cancel current request","Revision notes (offline)"};
    int i=choose("Chat menu",items,7);
    if(i==0)request_history(-1,true);
    else if(i==1)begin_reply();
    else if(i==2){
        const char *confirm[]={"Keep current chat","Start new chat (save this one)"};
        if(choose("Start another task?",confirm,2)==1&&!send_message("new_chat",""))show_error(3,"Reconnect Mac to start a new chat.");
    } else if(i==3)topics();
    else if(i==4)ask_model(true);
    else if(i==5&&!send_message("cancel",""))show_error(3,"Reconnect Mac to cancel the request.");
    else if(i==6)help();
}
static void help(void)
{
    const char *groups[]={"Electrolysis basics","Aqueous: which ion?","Half-equations","Industrial electrolysis","Calculations: Q=It","Tests and observations","Redox / balancing / controls"};
    int g=choose("Revision notes",groups,7),i;
    if(g<0)return;
    if(g<6){const int map[]={0,1,2,3,7,8};revision_text(map[g]);return;}
    const char *items[]={"Oxidation numbers and agents","Balancing redox equations","Displacement / reactivity","Typing / USB / voice"};
    i=choose("Redox",items,4);
    if(i>=0){const int map[]={4,6,9,5};revision_text(map[i]);}
}
static void symbols(void)
{
    const char *labels[]={"space","-> reaction arrow","e- electron","(aq) aqueous","(s) solid","(l) liquid","(g) gas"};
    const char *text[]={" "," -> ","e-","(aq)","(s)","(l)","(g)"};
    int i=choose("Insert a symbol",labels,7);if(i>=0)insert(text[i]);
}
static void filter_phrases(void)
{
    phrase_total=phrase_search(phrase_query,phrase_matches,PHRASE_LIMIT);
    phrase_selected=phrase_top=0;dirty=true;
}
static void open_phrases(void)
{
    phrase_query[0]=0;phrase_letters=true;screen=PHRASES;filter_phrases();
}
static void phrase_key(int key)
{
    if(key==KEY_EXIT){screen=COMPOSE;dirty=true;return;}
    if(key==KEY_F4){how_to_ask();return;}
    if(key==KEY_F1||key==KEY_EXE){
        if(!phrase_total)return;
        const phrase_t *phrase=phrases+phrase_matches[phrase_selected];
        char first=phrase->text[0],before=cursor?question[cursor-1]:' ';
        bool space=cursor&&((first>='a'&&first<='z')||(first>='A'&&first<='Z'))&&
            ((before>='a'&&before<='z')||(before>='A'&&before<='Z')||(before>='0'&&before<='9')||before==')');
        if(strlen(question)+strlen(phrase->text)+space>=QCAP){strcpy(status,"Not enough space for phrase; shorten draft");screen=COMPOSE;dirty=true;return;}
        if(space)insert(" ");
        insert(phrase->text);cursor-=phrase->cursor_back;
        shifted=false;screen=COMPOSE;dirty=true;
        strcpy(status,"Phrase inserted - add values, then F1 send");return;
    }
    if(key==KEY_ALPHA||key==KEY_F2){phrase_letters=!phrase_letters;dirty=true;return;}
    if(key==KEY_F3||key==KEY_ACON){phrase_query[0]=0;filter_phrases();return;}
    if(key==KEY_DEL){int n=strlen(phrase_query);if(n)phrase_query[n-1]=0;filter_phrases();return;}
    if(key==KEY_UP||key==KEY_DOWN||key==KEY_F5||key==KEY_F6){
        if(!phrase_total)return;
        int delta=key==KEY_UP?-1:key==KEY_DOWN?1:key==KEY_F5?-PHRASE_ROWS:PHRASE_ROWS;
        phrase_selected+=delta;
        if(phrase_selected<0)phrase_selected=0;
        if(phrase_selected>=phrase_total)phrase_selected=phrase_total-1;
        if(phrase_selected<phrase_top)phrase_top=phrase_selected;
        if(phrase_selected>=phrase_top+PHRASE_ROWS)phrase_top=phrase_selected-PHRASE_ROWS+1;
        dirty=true;return;
    }
    char character=0;
    if(phrase_letters)character=alpha_character(key);
    else {int digit=keycode_digit(key);if(digit>=0)character='0'+digit;else if(key==KEY_DOT)character=' ';}
    int n=strlen(phrase_query);
    if(character&&n<(int)sizeof phrase_query-1){phrase_query[n]=character;phrase_query[n+1]=0;filter_phrases();}
}
static void type_key(int key)
{
    if(shifted){
        shifted=false;const char *text=yellow_math(key);
        if(text){insert(text);return;}
        strcpy(status,"Use F5 symbols for other yellow functions");dirty=true;return;
    }
    const char *fixed=unlettered_math(key);if(fixed){insert(fixed);return;}
    if(letters){
        char character=alpha_character(key);if(character){char s[2]={character,0};insert(s);}
        return;
    }
    int digit=keycode_digit(key);if(digit>=0){char s[2]={(char)('0'+digit),0};insert(s);return;}
    switch(key){
    case KEY_ADD:insert("+");break;case KEY_SUB:insert("-");break;case KEY_MUL:insert("*");break;
    case KEY_DIV:case KEY_FRAC:insert("/");break;case KEY_LEFTP:insert("(");break;case KEY_RIGHTP:insert(")");break;
    case KEY_COMMA:insert(",");break;case KEY_DOT:insert(".");break;case KEY_ARROW:insert("=");break;
    case KEY_XOT:insert("x");break;case KEY_LOG:insert("log(");break;case KEY_LN:insert("ln(");break;
    case KEY_SIN:insert("sin(");break;case KEY_COS:insert("cos(");break;case KEY_TAN:insert("tan(");break;
    }
}
static void scroll_text(int key)
{
    if(key==KEY_UP){if(top>0)top--;}
    else if(key==KEY_DOWN){if(top+ROWS<nlines)top++;}
    else if(key==KEY_F5||key==KEY_LEFT){top-=ROWS;if(top<0)top=0;}
    else if(key==KEY_F6||key==KEY_RIGHT){if(top+ROWS<nlines)top+=ROWS;}
    dirty=true;
}
int main(void)
{
    /* Casio otherwise resumes the already-returned add-in and immediately
       exits again when its icon is selected a second time. */
    gint_setrestart(1);
    dfont(&font_math);usb_interface_t const *interfaces[]={&usb_ff_bulk,NULL};
    usb_started=usb_open(interfaces,GINT_CALL_NULL)==0;
    if(!usb_started)strcpy(status,"USB unavailable; OPTN revision notes");
    bool greeted=false,was_open=false;unsigned loop=0;
    for(;;){
        bool open=usb_started&&usb_is_open();
        if(open&&!was_open){greeted=false;dirty=true;}
        if(!open&&was_open){connected=false;greeted=false;waiting=false;voice_active=false;voice_id++;if(screen!=TASK_FIELD)strcpy(status,"USB disconnected - chat saved on Mac");dirty=true;}
        was_open=open;
        if(open){receive();if(connected&&!greeted)greeted=send_message("hello","ChemLink fx-CG50 v1.1 electrolysis redox"); /* write only after the Mac said ready */}
        if(dirty)draw();
        if(capture_pending&&open){capture_pending=false;usb_fxlink_screenshot(false);}
        key_event_t event=pollevent();
        if(event.type==KEYEV_DOWN){
            int key=event.key;
            if(key==KEY_MENU)break;
            if(key==KEY_OPTN&&!voice_active&&!task_active&&screen!=PHRASES){chat_menu();}
            else if(screen==PHRASES)phrase_key(key);
            else if(screen==COMPOSE||screen==TASK_FIELD){
                if(key==KEY_SHIFT){shifted=!shifted;dirty=true;}
                else if(key==KEY_ALPHA||key==KEY_F2){letters=!letters;shifted=false;dirty=true;}
                else if(key==KEY_F1||key==KEY_EXE){shifted=false;if(screen==TASK_FIELD)next_field(false);else ask_model(false);}
                else if(key==KEY_F3){if(screen==TASK_FIELD){strncpy(field_values[field_index],question,TASK_VALUE-1);if(field_index>0){field_index--;load_field();}else cancel_task();}else request_history(-1,true);}
                else if(key==KEY_F4){if(screen==TASK_FIELD)next_field(true);else open_phrases();}
                else if(key==KEY_F5)symbols();else if(key==KEY_F6)start_voice();
                else if(key==KEY_EXIT){if(screen==TASK_FIELD)cancel_task();else show_latest();}
                else if(key==KEY_LEFT){cursor=previous_char(question,cursor);dirty=true;}
                else if(key==KEY_RIGHT){if(question[cursor])cursor+=char_bytes(question+cursor);dirty=true;}
                else if(key==KEY_DEL){if(cursor>0){int p=previous_char(question,cursor);memmove(question+p,question+cursor,strlen(question+cursor)+1);cursor=p;}dirty=true;}
                else if(key==KEY_ACON){question[0]=0;cursor=0;shifted=false;dirty=true;}
                else type_key(key);
            } else if(screen==TASK_RESULT||screen==TASK_REVIEW){
                if(key==KEY_F1||key==KEY_EXE){if(waiting){show_text(TASK_REVIEW,"Previous model request is still running. EXIT to draft, then OPTN to cancel it. Your task is kept.");}else {task_active=false;ask_model(false);}}
                else if(key==KEY_F2)edit_task();
                else if(key==KEY_F4)topics();
                else if(key==KEY_EXIT){task_active=false;screen=COMPOSE;dirty=true;strcpy(status,connected?"Task ready - F1 sends to Mac":"Task ready - connect Mac for AI");}
                else scroll_text(key);
            } else if(screen==RECORDING){
                if(key==KEY_F6||key==KEY_EXE)stop_voice(false);else if(key==KEY_EXIT)stop_voice(true);
            } else if(screen==DRAFT){
                if(key==KEY_F1||key==KEY_EXE){if(voice_in_field){voice_in_field=false;screen=TASK_FIELD;next_field(false);}else ask_model(false);}
                else if(key==KEY_F2||key==KEY_EXIT){screen=voice_in_field?TASK_FIELD:COMPOSE;dirty=true;}
                else if(key==KEY_F6)start_voice();else scroll_text(key);
            } else if(screen==RESPONSE){
                if(key==KEY_F1||key==KEY_EXE||key==KEY_EXIT)begin_reply();
                else if(key==KEY_F2||key==KEY_F3){begin_reply();insert(key==KEY_F2?"The first option.":"The second option.");ask_model(false);}
                else if(key==KEY_F4)request_history(-1,true);else scroll_text(key);
            } else if(screen==HISTORY){
                if(key==KEY_F1||key==KEY_EXE)begin_reply();
                else if(key==KEY_EXIT){if(history_return==COMPOSE){screen=COMPOSE;dirty=true;}else show_latest();}
                else if(key==KEY_UP)request_history(history_offset>0?history_offset-1:0,false);
                else if(key==KEY_DOWN)request_history(history_offset+1,false);
                else if(key==KEY_F5||key==KEY_LEFT)request_history(history_offset>ROWS?history_offset-ROWS:0,false);
                else if(key==KEY_F6||key==KEY_RIGHT)request_history(history_offset+ROWS,false);
            } else if(screen==THINKING){
                if(key==KEY_F1||key==KEY_EXIT)begin_reply();
                else if(key==KEY_F4)send_message("cancel","");else scroll_text(key);
            } else if(screen==ERROR_SCREEN){
                if(key==KEY_F1||key==KEY_EXE){if(error_kind==2)start_voice();else ask_model(error_kind==1||!question[0]);}
                else if(key==KEY_EXIT){screen=voice_in_field&&task_active?TASK_FIELD:COMPOSE;dirty=true;}
                else if(key==KEY_F4)request_history(-1,true);else scroll_text(key);
            } else if(screen==HELP){
                if(key==KEY_EXIT||key==KEY_F1){screen=COMPOSE;dirty=true;}else scroll_text(key);
            }
        }
        sleep_ms(10);loop++;
    }
    if(voice_active){char id[24];snprintf(id,sizeof id,"%u",voice_id);send_message("voice_cancel",id);}
    if(usb_started)usb_close();
    return 1;
}
