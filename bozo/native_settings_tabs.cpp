#include "decomp/guest_bytes.h"
#include "native_settings_tabs.h"
#include "native_env.h"
#include "native_camp_cheats.h"
#include "native_language.h"
#include "native_pad_icons.h"
#include "native_widescreen.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
namespace vp2s {
namespace {
// The Settings page (overlay mod017, mode 0xc of the camp: 495580 makes it, 495760 runs it). Its object (class 16af50):
// +4 camp, +c the camp's menu, +10 / +14 message banks (title, help), +18 the panel, +1c tab (1..3), +20 the tab's
// sub-list row (Change / Undo / Default), +68 state.
constexpr uint32_t kSettingsClass=0x16af50;
// The panel (class 16af60, 0x2990 bytes): +fc its message bank, +250 + 0x11c i its row labels (12), +fa0 + 0x11c k the
// rows' choices (13, numbered across the rows), +292c the row table, +2930 rows, +2934 the edited row, +2938 + 4 row the
// chosen value, +2970 tab, +297c non-zero while its rows are edited.
constexpr uint32_t kLabels=0x250,kChoices=0xfa0,kElement=0x11c;
constexpr unsigned kMaxRows=12,kMaxChoices=13;
// Port data below the game's image (native_camp_cheats.h uses 0x82000 .. 0x82c40): the panel and its real tab (the panel
// itself is told 1, the Game page, while a port tab is shown), the menu showing the tabs, the six-tab layout row, the
// row tables and the strings.
constexpr uint32_t kPanel=0x83000,kTab=0x83004,kMenu=0x83008,kTabsRow=0x83010,kRowTable=0x83040,kQuitTable=0x830a0,
                   kChoiceTable=0x830b0,kText=0x83100;   // kText + 0x40 * slot (up to 0x84000)
// Language (the voices and text of the player's other discs) is a tab of its own only when such a disc was found: Quit follows.
constexpr uint32_t kVideoTab=4,kGraphicsTab=5,kLanguageTab=6;
constexpr int kUnlimitedFrameRate=1000000;   // bozo::render::Renderer::kFrameRateUnlimited (checked in main.cpp)
bool languageTabOn(){return japaneseVoicesOffered() || !textLanguagesOffered().empty();}
uint32_t tabCount(){return languageTabOn()?7:6;}
uint32_t quitTab(){return tabCount();}
// The tabs whose rows the port builds in the Game page's panel.
bool windowTab(uint32_t tab){return tab==kVideoTab || tab==kGraphicsTab || (tab==kLanguageTab && languageTabOn());}
bool portTab(uint32_t tab){return tab>=kVideoTab && tab<=quitTab();}
// Message ids the port's rows carry (valid in the panel's bank: the Game page's first label and choices); the text site
// replaces what they show by the element.
constexpr uint16_t kLabelId=1,kChoiceIds[2]={2,3};

std::mutex lock;
std::function<std::optional<SettingsVideo>()> readVideo;
std::function<void(const SettingsVideo &)> writeVideo;
std::function<void()> quitGame;
// A change written is applied by the window at its next frame: until the window reports it (or a second passes), the
// tabs show what was written.
std::optional<SettingsVideo> pending;std::chrono::steady_clock::time_point pendingSince;
SettingsVideo undoTo;

uint32_t word(Runtime *rt,uint32_t at){
    if(at<0x80000 || at>0x1fffffc || (at&3))return 0;
    uint32_t v=0;if(const auto *p=guestBytes(rt,at,4))std::memcpy(&v,p,4);return v;
}
void put(Runtime *rt,uint32_t at,uint32_t v){if(auto *p=guestBytes(rt,at,4))std::memcpy(p,&v,4);}
void putHalf(Runtime *rt,uint32_t at,uint16_t v){if(auto *p=guestBytes(rt,at,2))std::memcpy(p,&v,2);}
void putByte(Runtime *rt,uint32_t at,uint8_t v){if(auto *p=guestBytes(rt,at,1))*p=v;}
// The game's message encoding: letters ASCII - 0x1f, '?' 0x20; codes 1..31 are the digits and punctuation below (read
// off the panel's font: every code drawn in a row, 2026-12-03). Other characters have no glyph known to be there.
uint8_t glyph(char c){
    static constexpr std::string_view kLow="0123456789-+% !\"#$&'()*,./:;<=>";
    if(c=='?')return 0x20;
    if(const auto at=kLow.find(c);at!=std::string_view::npos)return uint8_t(at+1);
    if((c>='A' && c<='Z') || (c>='a' && c<='z'))return uint8_t(c-0x1f);
    return 0x0e;   // a space
}
// A Latin-1 letter without its accent (the USA system font has none).
char plain(uint32_t cp){
    static constexpr std::string_view kFold="AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";   // 0xC0..0xFF
    if(cp>=0xC0 && cp<=0xFF)return kFold[cp-0xC0];
    return cp==0xBF?'?':cp==0xA1?'!':' ';
}
// Whether this run's system font is a European disc's, with the accented letters in Windows-1252 order. The USA font has
// none, and a fan translation's (Portuguese) keeps its own in slots of its own: "Português" asked it for a glyph past the
// font and stopped the game on Settings > Language (issue #46).
bool europeanFont(){
    const std::string code=runningTextLanguage();
    return code=="fr" || code=="de" || code=="it" || code=="es";
}
// UTF-8 text in the game's encoding. Past ASCII: with a European text disc laid at this start, its system font's own
// glyph (Windows-1252 byte - 0x20, written as the game's text does: two bytes, (code - 1) & 0x7f | 0x80 then
// (code - 1) >> 7: French "Réglages" holds c8 01 for é), else the plain letter.
uint32_t text(Runtime *rt,unsigned slot,std::string_view s){
    const bool european=europeanFont();
    std::string out;
    for(size_t i=0;i<s.size();){
        uint32_t cp=uint8_t(s[i]);
        if(cp>=0xC0 && cp<0xE0 && i+1<s.size()){cp=((cp&0x1f)<<6)|(uint8_t(s[i+1])&0x3f);i+=2;}
        else ++i;
        if(cp<0x80 || !european){if(out.size()+1>62)break;out.push_back(char(glyph(cp<0x80?char(cp):plain(cp))));continue;}
        if(out.size()+2>62)break;
        const uint32_t v=cp-0x20-1;out.push_back(char((v&0x7f)|0x80));out.push_back(char(v>>7));
    }
    const uint32_t at=kText+0x40*slot;
    auto *p=static_cast<uint8_t *>(guestBytes(rt,at,uint32_t(out.size())+1));if(!p)return at;
    std::memcpy(p,out.data(),out.size());p[out.size()]=0;return at;
}
// The pages' words in the language of this run's text (French, German, Italian, Spanish), else as written.
const char *tr(const char *english){
    struct Words{const char *word[5];};   // en, fr, de, it, es
    static constexpr Words kWords[]={
        {"Video","Vidéo","Video","Video","Vídeo"},
        {"Graphics","Graphismes","Grafik","Grafica","Gráficos"},
        {"Quit","Quitter","Beenden","Esci","Salir"},
        {"Language","Langue","Sprache","Lingua","Idioma"},
        {"Adjust the window and screen.","Régler la fenêtre et l'écran.","Fenster und Bildschirm einstellen.",
         "Regola la finestra e lo schermo.","Ajusta la ventana y la pantalla."},
        {"Adjust the picture quality.","Régler la qualité de l'image.","Bildqualität einstellen.",
         "Regola la qualità dell'immagine.","Ajusta la calidad de imagen."},
        {"Quit the game.","Quitter le jeu.","Das Spiel beenden.","Esci dal gioco.","Sale del juego."},
        {"Choose the language of the voices and text.","Choisir la langue des voix et du texte.",
         "Sprache der Stimmen und Texte wählen.","Scegli la lingua delle voci e del testo.",
         "Elige el idioma de las voces y el texto."},
        {"Quit the game?","Quitter le jeu ?","Spiel beenden?","Uscire dal gioco?","¿Salir del juego?"},
        {"Close the game and return to the desktop.","Fermer le jeu et revenir au bureau.",
         "Spiel schließen und zum Desktop zurückkehren.","Chiudi il gioco e torna al desktop.",
         "Cierra el juego y vuelve al escritorio."},
        {"Screen Size","Format d'écran","Bildformat","Formato schermo","Tamaño de pantalla"},
        {"16:9: more at the sides, or stretched as the PS2.","16:9 : plus sur les côtés, ou étiré comme la PS2.",
         "16:9: mehr an den Seiten, oder gestreckt wie die PS2.","16:9: più ai lati, o allungato come la PS2.",
         "16:9: más por los lados, o estirada como la PS2."},
        {"Standard","Standard","Standard","Standard","Estándar"},
        {"Widescreen","Large","Breitbild","Panoramico","Panorámica"},
        {"Stretched 16:9","16:9 étiré","16:9 gestreckt","16:9 allungato","16:9 estirada"},
        {"Display","Affichage","Anzeige","Visualizzazione","Pantalla"},
        {"Borderless covers the monitor as a window.","Sans bordure couvre l'écran en fenêtre.",
         "Randlos füllt den Monitor als Fenster.","Senza bordi copre il monitor come finestra.",
         "Sin bordes cubre el monitor como ventana."},
        {"Window","Fenêtre","Fenster","Finestra","Ventana"},
        {"Borderless","Sans bordure","Randlos","Senza bordi","Sin bordes"},
        {"Full Screen","Plein écran","Vollbild","Schermo intero","Pantalla completa"},
        {"Resolution","Résolution","Auflösung","Risoluzione","Resolución"},
        {"The window size, or the full screen mode.","Taille de la fenêtre ou mode plein écran.",
         "Fenstergröße oder Vollbildmodus.","Dimensione della finestra o schermo intero.",
         "Tamaño de la ventana o pantalla completa."},
        {"Pause When Inactive?","Pause si inactif ?","Pause wenn inaktiv?","Pausa se inattivo?","¿Pausa si está inactivo?"},
        {"Hold the game while another window is active.","Suspendre le jeu si une autre fenêtre est active.",
         "Spiel anhalten, wenn ein anderes Fenster aktiv ist.","Ferma il gioco se un'altra finestra è attiva.",
         "Detiene el juego si otra ventana está activa."},
        {"Yes","Oui","Ja","Sì","Sí"},
        {"No","Non","Nein","No","No"},
        {"Frame Rate","Fréquence d'images","Bildrate","Frequenza fotogrammi","Velocidad de fotogramas"},
        {"Above 60: pictures drawn between the game's own.","Au-delà de 60 : images ajoutées entre celles du jeu.",
         "Über 60: Bilder zwischen den Spielbildern.","Oltre 60: fotogrammi tra quelli del gioco.",
         "Más de 60: imágenes entre las del juego."},
        {"Monitor","Écran","Monitor","Monitor","Monitor"},
        {"Unlimited","Illimitée","Unbegrenzt","Illimitata","Ilimitada"},
        {"Anti-aliasing","Anticrénelage","Kantenglättung","Antialiasing","Antialiasing"},
        {"Smooth the edges of the 3D.","Adoucit les bords de la 3D.","Glättet die Kanten der 3D-Grafik.",
         "Smussa i bordi del 3D.","Suaviza los bordes del 3D."},
        {"Off","Non","Aus","No","No"},
        {"On","Oui","An","Sì","Sí"},
        {"Texture Filtering","Filtrage des textures","Texturfilterung","Filtro texture","Filtrado de texturas"},
        {"Sharper textures at a distance.","Textures plus nettes au loin.","Schärfere Texturen in der Ferne.",
         "Texture più nitide in lontananza.","Texturas más nítidas a distancia."},
        {"Voices","Voix","Stimmen","Voci","Voces"},
        {"The spoken language (Japanese: from your disc).","La langue parlée (japonais : de votre disque).",
         "Gesprochene Sprache (Japanisch: von deiner Disc).","La lingua parlata (giapponese: dal tuo disco).",
         "El idioma hablado (japonés: desde tu disco)."},
        {"English","Anglais","Englisch","Inglese","Inglés"},
        {"Japanese","Japonais","Japanisch","Giapponese","Japonés"},
        {"Text","Texte","Text","Testo","Texto"},
        {"Button Icons","Icônes des boutons","Tastensymbole","Icone dei tasti","Iconos de botones"},
        {"Auto follows the controller in use.","Auto suit la manette utilisée.","Auto folgt dem benutzten Controller.",
         "Auto segue il controller in uso.","Auto sigue el mando en uso."},
        {"Auto","Auto","Auto","Auto","Auto"},
        {"Subtitles and text. Shown from the next start.","Sous-titres et texte, au prochain lancement.",
         "Untertitel und Text, ab dem nächsten Start.","Sottotitoli e testo, dal prossimo avvio.",
         "Subtítulos y texto, desde el próximo inicio."}};
    const std::string code=runningTextLanguage();
    const int at=code=="fr"?1:code=="de"?2:code=="it"?3:code=="es"?4:0;
    if(!at)return english;
    for(const auto &w:kWords)if(!std::strcmp(w.word[0],english))return w.word[at];
    return english;
}
// A language's name as the menus list it: its own name with a European disc's font, else in English.
std::string languageName(const LanguageDisc &d){
    if(!europeanFont())return d.code=="pt"?"Portuguese":d.name;
    return d.code=="fr"?"Français":d.code=="de"?"Deutsch":d.code=="it"?"Italiano":d.code=="es"?"Español":d.name;
}

SettingsVideo current(){
    std::lock_guard l(lock);
    std::optional<SettingsVideo> now=readVideo?readVideo():std::nullopt;
    if(now){now->japaneseVoices=voiceLanguage()=="ja";now->text=textLanguage();now->stretched=widescreenStretched();now->buttonIcons=buttonIconsChoice();}
    if(pending){
        if((now && *now==*pending) || std::chrono::steady_clock::now()-pendingSince>std::chrono::seconds(1))pending.reset();
        else{SettingsVideo shown=*pending;if(now)shown.sizes=now->sizes;return shown;}
    }
    return now.value_or(SettingsVideo{});
}
void write(const SettingsVideo &v){
    std::lock_guard l(lock);
    if(!writeVideo)return;   // no window (headless): nothing to change
    static constexpr const char *kDisplay[]={"window","borderless","full screen"};
    std::fprintf(stderr,"[vp2s:settings] Video: widescreen %d, %s %dx%d, frame rate %d, anti-aliasing %d, texture filter %d, pause %d\n",
                 v.widescreen,kDisplay[int(v.display)],v.width,v.height,v.frameRate,v.antiAliasing,v.textureFilter,v.pauseInBackground);
    pending=v;pendingSince=std::chrono::steady_clock::now();writeVideo(v);
    if(v.stretched!=widescreenStretched())setWidescreenStretched(v.stretched);
    if(v.japaneseVoices!=(voiceLanguage()=="ja"))setVoiceLanguage(v.japaneseVoices?"ja":"en");
    if(v.text!=textLanguage())setTextLanguage(v.text);
    if(v.buttonIcons!=buttonIconsChoice())setButtonIconsChoice(v.buttonIcons);
}

// A tab's rows: what each one edits, its label, help line and choices (two columns, as many lines as they take).
enum class Field{ScreenSize,Display,Resolution,Pause,FrameRate,AntiAliasing,TextureFilter,Voices,Text,ButtonIcons};
struct Row{Field field;std::string label,help;std::vector<std::string> choices;};
// The page the panel shows now, built when it is (its choice count fixed until it is built again), and the sizes its
// Resolution row lists.
struct Page{uint32_t tab=0;std::vector<Row> rows;std::vector<std::pair<int,int>> sizes;std::vector<std::string> texts;std::vector<int> rates;};
Page page;

// The Resolution row's sizes: the window's offered sizes of the picture's shape (4:3, or 16:9 with Widescreen), the
// largest that fit the panel (its 13 choices less the Video page's other rows' 8: five), with the size set now always
// among them. Six crashed every monitor with six such sizes or more (issues #16, #17: 3840x2160, the Video tab).
constexpr size_t kResolutions=kMaxChoices-(3+3+2);
std::vector<std::pair<int,int>> resolutionChoices(const SettingsVideo &v){
    std::vector<std::pair<int,int>> fit,sizes=v.sizes;
    // Diagnostic (VP2S_BOZO_DEBUG_WINDOW_SIZES=640x480,800x600,...): the sizes a monitor offers, for hidden windows (none).
    if(const char *list=VP2S_ENV("VP2S_BOZO_DEBUG_WINDOW_SIZES")){sizes.clear();
        for(const char *c=list;*c;){char *e=nullptr;const long w=std::strtol(c,&e,10);if(*e!='x')break;const long h=std::strtol(e+1,&e,10);
            sizes.push_back({int(w),int(h)});c=*e==','?e+1:e;}}
    for(const auto &s:sizes)if(s.second>0 && (v.widescreen?s.first*9==s.second*16:s.first*3==s.second*4))fit.push_back(s);
    if(fit.empty())for(const auto &s:std::initializer_list<std::pair<int,int>>{{640,480},{960,720},{1280,960}})fit.push_back(s);
    std::sort(fit.begin(),fit.end());fit.erase(std::unique(fit.begin(),fit.end()),fit.end());
    const std::pair<int,int> now{v.width,v.height};
    while(fit.size()>kResolutions)fit.erase(fit.begin()+(fit.front()==now?1:0));
    if(std::find(fit.begin(),fit.end(),now)==fit.end()){if(fit.size()==kResolutions)fit.erase(fit.begin());fit.push_back(now);std::sort(fit.begin(),fit.end());}
    return fit;
}
std::string sizeName(std::pair<int,int> s){return std::to_string(s.first)+" x "+std::to_string(s.second);}
void buildPage(uint32_t tab){
    page=Page{};page.tab=tab;
    if(tab==kVideoTab){
        const SettingsVideo v=current();page.sizes=resolutionChoices(v);
        std::vector<std::string> sizes;for(const auto &s:page.sizes)sizes.push_back(sizeName(s));
        page.rows={{Field::ScreenSize,tr("Screen Size"),tr("16:9: more at the sides, or stretched as the PS2."),{tr("Standard"),tr("Widescreen"),tr("Stretched 16:9")}},
                   {Field::Display,tr("Display"),tr("Borderless covers the monitor as a window."),{tr("Window"),tr("Borderless"),tr("Full Screen")}},
                   {Field::Resolution,tr("Resolution"),tr("The window size, or the full screen mode."),sizes},
                   {Field::Pause,tr("Pause When Inactive?"),tr("Hold the game while another window is active."),{tr("Yes"),tr("No")}}};
    }else if(tab==kGraphicsTab){
        // The game's 60, the monitor's, set rates and unlimited (no vsync: not tied to the monitor).
        const SettingsVideo v=current();page.rates={0,-1,120,144,240,kUnlimitedFrameRate};
        // A rate set in video.ini that is none of these takes the place of the set rate nearest it: the page holds 6 + 2 +
        // 2 + 3 = 13 choices, the panel's most.
        if(std::find(page.rates.begin(),page.rates.end(),v.frameRate)==page.rates.end() && v.frameRate>0 && v.frameRate<kUnlimitedFrameRate){
            auto nearest=page.rates.begin()+2;
            for(auto it=page.rates.begin()+2;it!=page.rates.end()-1;++it)if(std::abs(*it-v.frameRate)<std::abs(*nearest-v.frameRate))nearest=it;
            *nearest=v.frameRate;std::sort(page.rates.begin()+2,page.rates.end()-1);}
        std::vector<std::string> rates;
        for(const int r:page.rates)rates.push_back(r==0?"60":r<0?tr("Monitor"):r>=kUnlimitedFrameRate?tr("Unlimited"):std::to_string(r));
        page.rows={{Field::FrameRate,tr("Frame Rate"),tr("Above 60: pictures drawn between the game's own."),rates},
                   {Field::AntiAliasing,tr("Anti-aliasing"),tr("Smooth the edges of the 3D."),{tr("Off"),tr("On")}},
                   {Field::TextureFilter,tr("Texture Filtering"),tr("Sharper textures at a distance."),{tr("Off"),tr("On")}},
                   {Field::ButtonIcons,tr("Button Icons"),tr("Auto follows the controller in use."),{tr("Auto"),"PlayStation","Xbox"}}};
    }else if(tab==kLanguageTab){
        if(japaneseVoicesOffered())page.rows.push_back({Field::Voices,tr("Voices"),tr("The spoken language (Japanese: from your disc)."),{tr("English"),tr("Japanese")}});
        if(const auto offered=textLanguagesOffered();!offered.empty()){
            Row row{Field::Text,tr("Text"),tr("Subtitles and text. Shown from the next start."),{"English"}};page.texts={"en"};
            for(const auto *d:offered){row.choices.push_back(languageName(*d));page.texts.push_back(d->code);}
            page.rows.push_back(std::move(row));}
    }
}
// The choice shown for a row (0 the first). Pause When Inactive? lists Yes first.
uint32_t choiceOf(const SettingsVideo &v,const Row &row){
    switch(row.field){
    case Field::ScreenSize:return v.widescreen?(v.stretched?2:1):0;
    case Field::Display:return uint32_t(v.display);
    case Field::Resolution:{const auto at=std::find(page.sizes.begin(),page.sizes.end(),std::pair{v.width,v.height});
        return at==page.sizes.end()?0:uint32_t(at-page.sizes.begin());}
    case Field::Pause:return v.pauseInBackground?0:1;
    case Field::FrameRate:{const auto at=std::find(page.rates.begin(),page.rates.end(),v.frameRate);
        return at==page.rates.end()?0:uint32_t(at-page.rates.begin());}
    case Field::AntiAliasing:return v.antiAliasing;
    case Field::TextureFilter:return v.textureFilter;
    case Field::Voices:return v.japaneseVoices;
    case Field::ButtonIcons:return uint32_t(v.buttonIcons);
    case Field::Text:{const auto at=std::find(page.texts.begin(),page.texts.end(),v.text);
        return at==page.texts.end()?0:uint32_t(at-page.texts.begin());}}
    return 0;
}
void choose(SettingsVideo &v,const Row &row,uint32_t choice){
    choice=std::min<uint32_t>(choice,uint32_t(row.choices.size())-1);
    switch(row.field){
    case Field::ScreenSize:v.widescreen=choice>=1;v.stretched=choice==2;break;
    case Field::Display:v.display=SettingsVideo::Display(choice);break;
    case Field::Resolution:if(choice<page.sizes.size()){v.width=page.sizes[choice].first;v.height=page.sizes[choice].second;}break;
    case Field::Pause:v.pauseInBackground=choice==0;break;
    case Field::FrameRate:if(choice<page.rates.size())v.frameRate=page.rates[choice];break;
    case Field::AntiAliasing:v.antiAliasing=choice==1;break;
    case Field::TextureFilter:v.textureFilter=choice==1;break;
    case Field::Voices:v.japaneseVoices=choice==1;break;
    case Field::ButtonIcons:v.buttonIcons=int(choice);break;
    case Field::Text:if(choice<page.texts.size())v.text=page.texts[choice];break;}
}
// A tab's Default: the engine's defaults for that tab's settings, the other tab's kept.
SettingsVideo defaults(SettingsVideo v,uint32_t tab){
    const SettingsVideo d;
    if(tab==kVideoTab){v.widescreen=d.widescreen;v.stretched=d.stretched;v.display=d.display;v.width=d.width;v.height=d.height;v.pauseInBackground=d.pauseInBackground;}
    else if(tab==kLanguageTab){v.japaneseVoices=d.japaneseVoices;v.text=d.text;}
    else{v.frameRate=d.frameRate;v.antiAliasing=d.antiAliasing;v.textureFilter=d.textureFilter;v.buttonIcons=d.buttonIcons;}
    return v;
}

// The text slots: tab labels, tab help lines, the question, the Quit row, then the page's row labels, help lines and
// choices.
enum Slot:unsigned{kTabLabel,kTabHelp=kTabLabel+4,kQuestion=kTabHelp+4,kQuitRow,kRowLabel,
                   kRowHelp=kRowLabel+kMaxRows,kRowChoice=kRowHelp+kMaxRows};
static_assert(kText+0x40*(kRowChoice+kMaxChoices)<=0x84000);

uint32_t settingsOf(Runtime *rt,uint32_t menu){
    const uint32_t camp=word(rt,menu+0x12c),s=camp?word(rt,camp+0x40):0;
    return s && word(rt,s)==kSettingsClass?s:0;
}
// The tab the panel shows: the port's record for it, else its own +2970.
uint32_t realTab(Runtime *rt,uint32_t panel){return word(rt,kPanel)==panel?word(rt,kTab):word(rt,panel+0x2970);}
void putTables(Runtime *rt,uint32_t tab){
    if(page.tab!=tab)buildPage(tab);
    // Rows: y, label id, choices, count, columns (2), lines, 0. Choices: column, line, id. A row is 66 high for one line of
    // choices and 28 more for each further line (the Environment page's two-line rows).
    uint32_t y=0,choices=kChoiceTable;unsigned flat=0;
    for(unsigned r=0;r<page.rows.size();++r){
        const auto &row=page.rows[r];const uint32_t at=kRowTable+12*r,count=uint32_t(row.choices.size()),lines=(count+1)/2;
        if(flat+count>kMaxChoices || r>=kMaxRows)throw std::runtime_error("native settings page over the panel's 13 choices");
        putHalf(rt,at,uint16_t(y));putHalf(rt,at+2,kLabelId);put(rt,at+4,choices);
        putByte(rt,at+8,uint8_t(count));putByte(rt,at+9,2);putByte(rt,at+10,uint8_t(lines));putByte(rt,at+11,0);
        for(unsigned k=0;k<count;++k,choices+=4){putByte(rt,choices,uint8_t(k%2));putByte(rt,choices+1,uint8_t(k/2));putHalf(rt,choices+2,kChoiceIds[k%2]);}
        flat+=count;y+=66+28*(lines-1);
    }
    // Quit: one row, a label and no choices.
    putHalf(rt,kQuitTable,0);putHalf(rt,kQuitTable+2,kLabelId);put(rt,kQuitTable+4,0);put(rt,kQuitTable+8,0x00010202);
}
// The panel's values from the window's settings (498fa0's part for the port's tabs), and back (4988b0's). On a tab
// switch 497140 fills before it builds the page: the page is made here then (and kept for the build).
void fillValues(Runtime *rt,uint32_t panel,uint32_t tab){
    if(!windowTab(tab))return;
    if(page.tab!=tab)buildPage(tab);
    const SettingsVideo v=current();
    for(unsigned r=0;r<page.rows.size();++r)put(rt,panel+0x2938+4*r,choiceOf(v,page.rows[r]));
}
void applyValues(Runtime *rt,uint32_t panel,uint32_t tab){
    if(!windowTab(tab) || page.tab!=tab)return;
    SettingsVideo v=current();const SettingsVideo was=v;
    for(unsigned r=0;r<page.rows.size();++r)choose(v,page.rows[r],word(rt,panel+0x2938+4*r));
    if(!(v==was))write(v);
}
void quit(){
    std::fprintf(stderr,"[vp2s:settings] Quit: the game ends\n");
    std::function<void()> f;{std::lock_guard l(lock);f=quitGame;}
    if(f)f();
}
constexpr uint32_t kSites[]={0x495bec,0x495c84,0x495ca0,0x495ca8,0x495cb0,0x496028,0x4961d8,0x496268,0x497154,0x497160,0x4976c0,
                             0x4988d4,0x498fa4,0x499898};
}
void setSettingsVideoBridge(std::function<std::optional<SettingsVideo>()> read,std::function<void(const SettingsVideo &)> write){
    std::lock_guard l(lock);readVideo=std::move(read);writeVideo=std::move(write);
}
void setSettingsQuit(std::function<void()> f){std::lock_guard l(lock);quitGame=std::move(f);}
bool settingsTabsOn(){
    static const bool on=[]{const char *v=VP2S_ENV("VP2S_SETTINGS_TABS");return !v || std::string_view(v)!="0";}();
    return on;
}
bool settingsTabsSite(uint32_t pc){return std::find(std::begin(kSites),std::end(kSites),pc)!=std::end(kSites);}
std::optional<uint32_t> settingsTabsRow(Runtime *rt,uint32_t menu){
    if(!rt || !settingsTabsOn())return std::nullopt;
    // Title 8 (Settings), six or seven entries 25 apart (list height 25 n - 10, as the game's rows), labels from 0x2c:
    // Game, Environment, Controls, then 0x2f.., which the text site names Video, Graphics, (Language,) Quit.
    const uint32_t tabs=tabCount();
    put(rt,kTabsRow,8);put(rt,kTabsRow+4,25*tabs-10);put(rt,kTabsRow+8,tabs);put(rt,kTabsRow+12,0x2c);
    put(rt,kMenu,menu);
    return kTabsRow;
}
std::optional<bool> nativeSettingsTabsInstruction(R5900Context *c,Runtime *rt,uint32_t pc){
    if(!settingsTabsSite(pc))return std::nullopt;
    if(!c || !rt)throw std::runtime_error("native settings tabs site has no CPU record");
    if(!settingsTabsOn())return false;
    const auto reg=[&](int i){return c->r[i].uw[0];};
    const auto set=[&](int i,uint32_t v){c->r[i].ud[0]=v;};
    switch(pc){
    case 0x495bec:{
        // State 2 (the tab list), the highlight moved from a0 to s2 (the game wraps over three: 1 up -> 3, 3 down -> 1):
        // over six or seven instead, before the highlight, help line, feather and panel follow s2. v1: the pad's repeat bits.
        const uint32_t s=reg(17),from=reg(4);
        const uint32_t tabs=tabCount(),to=(reg(3)&0x10)?(from>1?from-1:tabs):(from<tabs?from+1:1);
        set(18,to);put(rt,s+0x1c,to);
        return false;
    }
    case 0x495c84:   // Confirm on a tab: the feather stays on Quit (Quit asks at once, the list stays).
        if(word(rt,reg(17)+0x1c)==quitTab()){set(5,quitTab());return true;}
        return false;
    case 0x495ca0:{  // `sw v1, 0x2088(a0)`: the tab's sub-list is variant tab + 6; the port's panel tabs take the Game tab's (7).
        const uint32_t tab=word(rt,reg(17)+0x1c);
        if(windowTab(tab)){undoTo=current();set(3,7);return false;}
        return tab==quitTab();  // Quit: no sub-list
    }
    case 0x495ca8:return word(rt,reg(17)+0x1c)==quitTab();   // no list change for Quit
    case 0x495cb0:   // the next state: Quit goes to the question (state 7, Undo's: bank +14, message 0x38)
        if(word(rt,reg(17)+0x1c)==quitTab()){set(2,6);return true;}
        return false;
    case 0x496028:case 0x496268:{
        // State 8 (Undo answered Yes) / 10 (Default answered Yes): the tab's own restore. v1 0 takes none of the game's;
        // the panel is then rebuilt (497140 with 0) and state 3 shows the sub-list again.
        const uint32_t tab=word(rt,reg(17)+0x1c);
        if(windowTab(tab)){write(pc==0x496028?undoTo:defaults(current(),tab));set(3,0);return true;}
        if(tab==quitTab() && pc==0x496028){quit();set(3,0);return true;}
        return false;
    }
    case 0x4961d8:   // after the question: Quit's No returns to the tab list (state 1), not to a sub-list (3)
        if(word(rt,reg(17)+0x1c)==quitTab()){set(2,1);return true;}
        return false;
    case 0x497154:   // 497140(panel, tab): the tab shown now, against the one asked for
        set(2,realTab(rt,reg(16)));return true;
    case 0x497160:{  // its store: the port's record of the real tab; the panel itself is told Game for the port's tabs
        const uint32_t tab=reg(5);
        put(rt,kPanel,reg(16));put(rt,kTab,tab);
        page=Page{};   // made again for the tab shown (its sizes as they are now)
        if(tab>=kVideoTab)set(5,1);
        return false;
    }
    case 0x4976c0:{  // the Game page's build (497670) after it set its table: the port's table for its tabs
        const uint32_t panel=reg(4),tab=realTab(rt,panel);
        if(windowTab(tab)){putTables(rt,tab);put(rt,panel+0x292c,kRowTable);put(rt,panel+0x2930,uint32_t(page.rows.size()));}
        else if(tab==quitTab()){putTables(rt,tab);put(rt,panel+0x292c,kQuitTable);put(rt,panel+0x2930,1);}
        return false;
    }
    case 0x4988d4:case 0x498fa4:{
        // 4988b0 (the panel's values written to the game's settings) / 498fa0 (read from them) switch on +2970: the port's
        // tabs do their own and leave the game's settings alone (a0 / a1 0 takes no case).
        const uint32_t panel=reg(4),tab=realTab(rt,panel);
        if(!portTab(tab))return false;
        if(pc==0x4988d4){applyValues(rt,panel,tab);set(4,0);}
        else{fillValues(rt,panel,tab);set(5,0);}
        return true;
    }
    case 0x499898:   // the panel's set-up (4995b0) clears its tab: so does the port's record
        put(rt,kPanel,reg(18));put(rt,kTab,0);
        return false;
    }
    return false;
}
bool settingsTabsText(R5900Context *c,Runtime *rt){
    if(!settingsTabsOn())return false;
    const uint32_t element=c->r[18].uw[0],id=c->r[17].uw[0],bank=c->r[19].uw[0];
    const uint32_t menu=word(rt,kMenu);
    if(!menu || word(rt,menu+0x10)!=camp::kMenuClass)return false;
    const auto answer=[&](uint32_t at){c->r[2].ud[0]=at;return true;};
    // The list's fourth to sixth labels (0x2f..0x31: the sub-list's Change, Undo and Default in the game).
    const uint32_t tabs=tabCount();
    const auto tabName=[&](uint32_t tab)->const char *{return tr(tab==kVideoTab?"Video":tab==kGraphicsTab?"Graphics":tab==quitTab()?"Quit":"Language");};
    if(word(rt,menu+0x2088)==6 && word(rt,menu+0x2080)==tabs && bank==word(rt,menu+0x2098))
        for(unsigned k=3;k<tabs;++k)
            if(element==menu+camp::kEntries+k*camp::kEntrySize+camp::kEntryText && id==0x2c+k)
                return answer(text(rt,kTabLabel+(k-3),tabName(k+1)));
    const uint32_t s=settingsOf(rt,menu);if(!s)return false;
    const uint32_t state=word(rt,s+0x68),tab=word(rt,s+0x1c);
    if(bank==word(rt,s+0x14)){
        // The tab list's help line (0x39 + tab; the sub-list's are 0x3c + row, from state 3).
        if((state==1 || state==2) && portTab(tab) && id==0x39+tab)
            return answer(text(rt,kTabHelp+(tab-kVideoTab),tr(tab==kVideoTab?"Adjust the window and screen.":tab==kGraphicsTab?"Adjust the picture quality.":
                                                       tab==quitTab()?"Quit the game.":"Choose the language of the voices and text.")));
        if(tab==quitTab() && id==0x38)return answer(text(rt,kQuestion,tr("Quit the game?")));
    }
    const uint32_t panel=word(rt,s+0x18);if(!panel)return false;
    const uint32_t shown=realTab(rt,panel);
    if(!portTab(shown) || bank!=word(rt,panel+0xfc))return false;
    if(shown==quitTab()){
        if(element==panel+kLabels)return answer(text(rt,kQuitRow,tr("Close the game and return to the desktop.")));
        return false;}
    if(page.tab!=shown)return false;
    unsigned flat=0;
    for(unsigned r=0;r<page.rows.size();++r){
        const auto &row=page.rows[r];
        if(element==panel+kLabels+kElement*r)return answer(text(rt,kRowLabel+r,row.label));
        for(unsigned k=0;k<row.choices.size();++k,++flat)
            if(element==panel+kChoices+kElement*flat)return answer(text(rt,kRowChoice+flat,row.choices[k]));
    }
    // The edited row's help line (the Game page's 0x40 + row, while the rows are edited).
    if(id>=0x40 && id<0x40+page.rows.size() && word(rt,panel+0x297c)!=0)
        return answer(text(rt,kRowHelp+id-0x40,page.rows[id-0x40].help));
    return false;
}
}
