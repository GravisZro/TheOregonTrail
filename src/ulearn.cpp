#include "ulearn.h"
#include "render.h"
#include "uui.h"
#include "app.h"

    void learnAboutTrail() {
        // Exact pages from 0xc6b0:0x51b drawn over the main-menu
        // BANNER/ornament backdrop. 0x1582 was 49 from 1df2(30,165).
        auto backdrop = [&]() {
            render::clear(0);
            if (auto* banner = assets.image("BANNER")) {
                render::drawSprite(banner, 0, 0, 306, 29, 8, 0, true);
                ornamentFrame(30, 165);
            }
        };
        auto waitPage = [&]() -> bool {
            waitSpacePrompt();
            return !render::quit;
        };
        const int base = 49;
        const char* pages[] = {
            "Try taking a journey by\\covered wagon across 2000\\miles of plains, rivers, and\\mountains.  Try!  On the\\plains, will you slosh your\\oxen through mud and\\water-filled ruts or will you\\plod through dust six inches\\deep?",
            "How will you cross the rivers?\\If you have money, you might\\take a ferry (if there is a\\ferry).  Or, you can ford the\\river and hope you and your\\wagon aren't swallowed alive!",
            "What about supplies?  Well, if\\you're low on food you can\\hunt.  You might get a buffalo...\\you might.  And there are\\bear in the mountains.",
            "At the Dalles, you can try\\navigating the Columbia River,\\but if running the rapids with\\a makeshift raft makes you\\queasy, better take the Barlow\\Road."
        };
        for (int i = 0; i < 4; ++i) {
            backdrop();
            int y = (i == 0) ? base + 0x12 : base + 0x1c;
            render::pascalText(36, y, pages[i], 15);
            if (!waitPage()) return;
        }
        // 0x5cd: second walkthrough page (drawn at base+0x12)
        backdrop();
        render::pascalText(36, base + 0x12,
            "If for some reason you don't\\survive -- your wagon burns,\\or thieves steal your oxen, or\\you run out of provisions, or\\you die of cholera -- don't\\give up!  Try again...and\\again...until your name is up\\with the others on The Oregon\\Top Ten.", 15);
        if (!waitPage()) return;
        // Control-S page
        backdrop();
        centeredText(base + 0x1e, "Control-S key");
        render::pascalText(36, base + 0x30,
            "You may turn the sound on or\\off during the program by\\pressing Control-S.", 15);
        if (!waitPage()) return;
        // Esc page
        backdrop();
        centeredText(base + 0x1e, "Esc key");
        render::pascalText(36, base + 0x30,
            "You may want to quit in the\\middle of the program.  If so,\\press the Escape (Esc) key\\twice whenever the computer is\\waiting for a response.", 15);
        if (!waitPage()) return;
        // Credits page (centered headings/names at original Y coordinates)
        backdrop();
        centeredText(0x46, "The software team responsible");
        centeredText(0x50, "for creation of this product includes:");
        const char* names[] = {"Ed Gratz", "Charolyn Kapplinger", "Mark Paquette", "Larry Phenow", "Julie Redland"};
        int yy = 0x64;
        for (int i = 0; i < 5; ++i) { centeredText(yy, names[i]); yy += 12; }
        waitPage();
    }

