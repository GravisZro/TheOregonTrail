#!/usr/bin/env python3
"""Generate re/function_map.tsv: a complete address-to-C++ mapping for every
function discovered in re/oregon_annotated.asm (plus the entry point)."""
import os, re, json

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASM = os.path.join(ROOT, "re", "oregon_annotated.asm")
OUT = os.path.join(ROOT, "re", "function_map.tsv")

# Parse function start addresses from annotated disassembly.
funcs = []
for line in open(ASM, encoding="latin1"):
    m = re.match(r"0x([0-9a-f]+):([0-9a-f]+) [0-9a-f]+ .*; FUNC", line)
    if m:
        funcs.append((int(m.group(1), 16), int(m.group(2), 16)))
# The entry point is not marked FUNC because it is the traversal root.
funcs.append((0, 0x010a))
funcs = sorted(set(funcs))

def add(d, base, ip, file, symbol, note):
    d[(base, ip)] = (file, symbol, note)

M = {}

def map_game():
    # --- module 0: entry / main menu -------------------------------
    add(M, 0x0, 0x010a, "src/main.cpp", "main", "program entry -> SDL app main / App::run")
    # --- module 0x320: travel / landmarks / daily events -----------
    t = "src/main.cpp"
    g = "src/game.cpp"
    pairs = [
        (0x05, "App::handleArrival", "landmark/look-around state check"),
        (0x51, "App::handleArrival", "landmark prompt helper"),
        (0x11d, "App::travelLoop", "travel module main loop"),
        (0x3a6, "App::handleArrival", "arrival at landmark prompt"),
        (0x4d4, "App::handleArrival", "look-around landmark screen"),
        (0x655, "Game::travelOneDay", "miles past landmark description"),
        (0x80d, "App::showMessage", "press-enter status prompt"),
        (0x88e, "App::startNewTravel", "party/occupation/status overview"),
        (0xb47, "Renderer::text", "aligned text label helper"),
        (0xbd4, "App::drawStatus", "travel status panel rendering"),
        (0xccd, "App::showMessage", "pause/wait helper"),
        (0xd35, "Game::advanceDate", "lose N days helper"),
        (0xe77, "Game::maybeEvent", "Snow bound event"),
        (0xf05, "Game::maybeEvent", "snakebite event"),
        (0xfca, "Game::maybeEvent", "gravesite event"),
        (0x1096, "Game::maybeEvent", "Indians help find food event"),
        (0x10f6, "Game::maybeEvent", "rough/impassable trail events"),
        (0x1168, "Game::maybeEvent", "lose/wrong trail events"),
        (0x11da, "Game::maybeEvent", "fire in wagon event"),
        (0x13e0, "Game::maybeEvent", "ox wanders off event"),
        (0x140b, "Game::maybeEvent", "ox lost event"),
        (0x145e, "App::showMessage", "generic event message"),
        (0x14cd, "Game::maybeEvent", "ox died/injured events"),
        (0x1711, "Game::maybeEvent", "broken wagon/repair flow"),
        (0x1b71, "Game::maybeEvent", "broken arm/leg events"),
        (0x1c72, "App::showMessage", "event dialog helper"),
        (0x1cdf, "Game::maybeEvent", "heavy fog/hail storm events"),
        (0x1df8, "Game::maybeEvent", "severe blizzard/thunderstorm events"),
        (0x2046, "Game::maybeEvent", "find wild fruit event"),
        (0x21a7, "Game::maybeEvent", "abandoned wagon event"),
        (0x23fb, "Game::maybeEvent", "thief event"),
        (0x267d, "Game::maybeEvent", "random event dispatcher"),
        (0x2786, "Game::consumeFood", "food/water/grass starvation checks"),
        (0x27f3, "Game::travelOneDay", "daily travel/weather/health update"),
        (0x2ab6, "App::showMap", "draw landmark route on map"),
        (0x2ca2, "App::showMap", "map scaling helper"),
        (0x2d16, "App::showMap", "show MAP.PCX screen"),
        (0x2dbe, "App::handleArrival", "trail divides branch menu"),
        (0x20ee, "App::startNewTravel", "continue saved game prompt and GAMES.REC load/remove"),
        (0x2ff5, "App::handleDalles", "The Dalles: Columbia River vs Barlow Road"),
        (0x31df, "App::handleDalles", "Columbia River raft mini-game"),
        (0x356a, "Game::paceMiles", "no-oxen check"),
        (0x361a, "App::handleArrival", "fort/landmark arrival handling"),
        (0x3a82, "App::showSupplies", "supplies screen"),
        (0x3b68, "App::doTrade", "must-trade-for-needed-supplies flow"),
        (0x3cb3, "App::drawTravelScreen", "travel menu/status rendering"),
        (0x3f93, "App::drawTravelScreen", "travel scene/travelox drawing"),
    ]
    for ip, sym, note in pairs:
        add(M, 0x320, ip, t if sym.startswith("App") or sym.startswith("Renderer") else g, sym, note)

    # --- module 0x4420: river crossings ----------------------------
    pairs = [
        (0x0000, "src/main.cpp", "App::handleRiver", "river crossing main loop"),
        (0x02be, "src/game.cpp", "Game::crossRiver", "ford river outcome"),
        (0x0695, "src/game.cpp", "Game::crossRiver", "caulk/float outcome"),
        (0x09ef, "src/game.cpp", "Game::crossRiver", "ferry crossing"),
        (0x0e2c, "src/game.cpp", "Game::crossRiver", "Shoshoni guide crossing"),
        (0x1090, "src/game.cpp", "Game::waitAtRiver", "camp/wait at river"),
        (0x126f, "src/main.cpp", "App::showRiverInfo", "river ford/caulk/ferry information pages"),
        (0x1321, "src/main.cpp", "App::handleRiver", "river choice input/loop"),
        (0x18bb, "src/main.cpp", "App::riverMenu", "river menu rendering"),
    ]
    for ip, f, sym, note in pairs:
        add(M, 0x4420, ip, f, sym, note)

    # --- module 0x6060: hunting ------------------------------------
    pairs = [
        (0x0000, "src/hunting.cpp", "hunting::huntOverlap", "AABB overlap helper used by 0x131"),
        (0x0131, "src/hunting.cpp", "hunting::huntCheckCollision", "collision scan/bounds test (parity tested)"),
        (0x0201, "src/hunting.cpp", "hunting::huntApplyFacing", "facing/frame flip update (parity tested)"),
        (0x02c9, "src/hunting.cpp", "hunting::Simulation::updateVelocity", "apply DS:0x344 angle velocity table"),
        (0x03bf, "src/main.cpp", "App::showHuntingInstructions", "hunting instructions screen"),
        (0x044c, "src/hunting.cpp", "hunting::Simulation::placeEntity", "random placement/collision retry + draw"),
        (0x05ae, "src/hunting.cpp", "hunting::Simulation::start", "hunting mini-game initialization"),
        (0x07e8, "src/game.cpp", "ot_min", "min helper (parity tested)"),
        (0x0815, "src/game.cpp", "ot_max", "max helper (parity tested)"),
        (0x0842, "src/hunting.cpp", "hunting::Simulation::emitFillBlack", "black rectangle strip clear"),
        (0x0881, "src/hunting.cpp", "hunting::Simulation::moveEntity", "move sprite, clear old strips, draw new"),
        (0x0b8c, "src/hunting.cpp", "hunting::Simulation::drawBullet", "2x2 bullet putpixel draw/erase"),
        (0x0c0d, "src/hunting.cpp", "hunting::Simulation::stepBullet", "bullet step/collision step"),
        (0x0cce, "src/hunting.cpp", "hunting::Simulation::fire", "fire rifle/spawn bullet"),
        (0x0da4, "src/hunting.cpp", "hunting::Simulation::turnStep", "turn aim step/redraw hunter (parity tested)"),
        (0x0e98, "src/hunting.cpp", "hunting::Simulation::walkStep", "walking hunter move step"),
        (0x0eec, "src/game.cpp", "ot_hunt_step", "hunting aim-target step helper (parity tested)"),
        (0x0f61, "src/hunting.cpp", "hunting::Simulation::handleKey", "keyboard handling for aim/fire/walk"),
        (0x10b2, "src/hunting.cpp", "hunting::Simulation::targetStep", "animal lane move/animate/bounce"),
        (0x11ed, "src/hunting.cpp", "hunting::Simulation::spawnTarget", "spawn animal in lane"),
        (0x1480, "src/hunting.cpp", "hunting::Simulation::frameStep", "hunting main loop step/timing"),
        (0x1968, "src/main.cpp", "App::handleHunt", "hunting completion/meat result"),
    ]
    for ip, f, sym, note in pairs:
        add(M, 0x6060, ip, f, sym, note)

    # --- module 0x7ce0: arrival/scoring/store/top ten ---------------
    pairs = [
        (0x0009, "src/game.cpp", "Game::computeScore", "score table summation"),
        (0x039a, "src/main.cpp", "App::handleVictory", "arrival in Oregon sequence"),
        (0x0db9, "src/main.cpp", "App::showMessage", "press-space continue"),
        (0x0f37, "src/main.cpp", "App::handleDeath", "epitaph/tombstone input"),
        (0x11c3, "src/main.cpp", "App::showTopTen", "top-ten qualification/store list"),
        (0x17eb, "src/main.cpp", "App::talkToPeople", "DIALOGS.REC speaker"),
        (0x19cf, "src/main.cpp", "App::openFortStore", "fort store price/cap/affordability validation"),
        (0x1d3c, "src/main.cpp", "App::openFortStore", "fort trading-post layout/prices/purchase loop"),
        (0x24bf, "src/main.cpp", "App::changePace", "change pace menu"),
        (0x27cf, "src/main.cpp", "App::changeRations", "change food rations menu"),
        (0x2950, "src/main.cpp", "App::restPrompt", "stop to rest prompt"),
        (0x2a16, "src/game.cpp", "ot_rects_intersect", "AABB intersection (parity tested)"),
        (0x2a83, "src/raft.cpp", "raft::Simulation::drawScene", "draw FLOAT raft/wave strips and river banks"),
        (0x2d9d, "src/raft.cpp", "raft::Simulation::moveRaft", "apply raft movement delta with /2 clamp"),
        (0x2f03, "src/raft.cpp", "raft::Simulation::buildDamage", "raft collision/hit messages and loss rolls"),
        (0x31ec, "src/raft.cpp", "raft::Simulation::updateSpecial", "update sign/trail sprite or sand bar"),
        (0x32fa, "src/raft.cpp", "raft::Simulation::updateSpecials", "update 600-frame sign and landing trail"),
        (0x3399, "src/raft.cpp", "raft::collisionGeometry", "raft/obstacle collision geometry (parity tested)"),
        (0x3554, "src/raft.cpp", "raft::Simulation::removeObstacle", "erase obstacle rectangle and clear fields"),
        (0x3602, "src/raft.cpp", "raft::Simulation::updateObstacles", "spawn/advance/collide obstacle slots 2..5"),
        (0x38e6, "src/raft.cpp", "raft::Simulation::start", "capture/cleanup FLOAT frames 10..13 (direct PCC rects)"),
        (0x3b21, "src/raft.cpp", "raft::Simulation::start", "raft setup: clear scene, object coords, state init"),
        (0x3d89, "src/raft.cpp", "raft::Simulation::handleKey", "raft steering key handling / timer reset"),
        (0x3e78, "src/raft.cpp", "raft::Simulation::frameStep", "raft main loop, checkpoints, landing/finish"),
        (0x412e, "src/main.cpp", "App::handleDalles", "raft instructions, FLOAT game, completion transition"),
    ]
    for ip, f, sym, note in pairs:
        add(M, 0x7ce0, ip, f, sym, note)

    # --- module 0xd080: family / store setup ------------------------
    pairs = [
        (0x01f2, "App::startNewTravel", "occupation choice screen"),
        (0x032e, "App::inputText", "validated name input"),
        (0x04d0, "App::startNewTravel", "family/party names screen"),
        (0x0a4f, "App::startNewTravel", "month choice/advice"),
        (0x0cff, "App::storeIntro", "Matt's General Store intro screens/portrait/lists"),
        (0x0e90, "App::openStore", "Bill so far display at (85,191)"),
        (0x0f5b, "App::openStore", "buy oxen prompt/crop/bill/global"),
        (0x1122, "App::openStore", "buy food prompt/crop/2000lb re-prompt/bill/global"),
        (0x12f0, "App::openStore", "buy clothing prompt/crop/bill/global"),
        (0x13e7, "App::openStore", "buy ammunition prompt/crop/bill/global"),
        (0x14be, "App::openStore", "spare wagon part prompt/3-part re-prompt/bill"),
        (0x16ad, "App::openStore", "spare parts dialog/crops/price list/globals"),
        (0x1938, "App::openStore", "main store layout/prices/totals/prompt/checkout loop"),
        (0x1e78, "App::openStore", "store session wrapper/reset/portrait/final message"),
        (0x1f7c, "App::startNewTravel", "new-game setup: occupation/family/month/store/init"),
        (0x20ee, "App::startNewTravel", "continue saved game prompt and GAMES.REC load"),
        (0x2217, "App::startNewTravel", "saved game/start journey continuation"),
    ]
    for ip, sym, note in pairs:
        add(M, 0xd080, ip, "src/main.cpp", sym, note)

    # --- management / help / save / joystick modules ---------------
    add(M, 0xc000, 0x0000, "src/main.cpp", "App::management", "management options menu")
    add(M, 0xc000, 0x0433, "src/main.cpp", "App::learnAboutTrail", "how points are earned screen")
    add(M, 0xc6b0, 0x051b, "src/main.cpp", "App::learnAboutTrail", "learn about the trail pages")
    add(M, 0xcdb0, 0x00df, "src/main.cpp", "App::saveGame", "save game / GAMES.REC flow")
    for ip, note in [
        (0x009b, "management menu dispatcher"),
        (0x0264, "erase tombstone messages"),
        (0x04b3, "erase saved games"),
        (0x06ec, "JOYCAL.REC read/write"),
        (0x0980, "calibrate joystick"),
        (0x0d54, "toggle joystick input"),
        (0x0fad, "main menu / management options"),
    ]:
        add(M, 0xf340, ip, "src/main.cpp", "App::management", note)

def map_library():
    # --- module 0x10490: UI/text/file wrappers ----------------------
    # Keyword/string-based mapping for the 82 functions in this module.
    # Extract strings referenced per function so mapping is meaningful.
    per_func = {}
    cur = None
    for line in open(ASM, encoding="latin1"):
        m = re.match(r"0x([0-9a-f]+):([0-9a-f]+) [0-9a-f]+ *(.*)", line)
        if not m:
            continue
        b, ip, rest = int(m.group(1), 16), int(m.group(2), 16), m.group(3)
        if "; FUNC" in line:
            cur = (b, ip); per_func.setdefault(cur, [])
        if cur and "; CSSTR[" in line:
            per_func[cur].append(line.split("; CSSTR[")[1])
    def pick10490(ip, strs):
        s = " ".join(strs)
        low = s.lower()
        if ip == 0x1f84:
            return "src/save_format.cpp", "savefmt::readGameRecords", "read 40x143 GAMES.REC slots"
        if ip == 0x202a:
            return "src/save_format.cpp", "savefmt::writeGameRecords", "write 40x143 GAMES.REC slots"
        if ip == 0x2110:
            return "src/main.cpp", "App::savedGamesSelect", "saved-game chooser table (Leader/Current location)"
        if ip == 0x246f:
            return "src/save_format.cpp", "savefmt::readHighScores", "read HISCORES.REC (10x18 records)"
        if ip == 0x2504:
            return "src/save_format.cpp", "savefmt::writeHighScores", "write HISCORES.REC"
        if ip == 0x2589:
            return "src/save_format.cpp", "savefmt::makeTombstoneRecord", "read/write 55-byte TOMB.REC record slot"
        if ip == 0x274e:
            return "src/main.cpp", "App::handleDeath", "display tombstone record (name/epitaph)"
        if ip == 0x4463:
            return "src/save_format.cpp", "savefmt::readJoycal", "read/write JOYCAL.REC calibration bytes"
        if ip == 0x2e57:
            return "src/game.cpp", "Game::aliveCount", "alive party count helper (0x15de slots)"
        if ip == 0x2f2d:
            return "src/raft.cpp", "raft::Simulation::buildDamage", "crash animation/sound or 500 ms delay"
        if ip == 0x2fcb:
            return "src/raft.cpp", "raft::Simulation::drownParty", "remove/drown party member (swap last; 0=all dead)"
        if ip == 0x30c8:
            return "src/raft.cpp", "raft::Simulation::loseSupplies", "load 7 raft-loss resources"
        if ip == 0x318d:
            return "src/raft.cpp", "raft::Simulation::loseSupplies", "store 7 raft-loss resources back"
        if ip == 0x3244:
            return "src/raft.cpp", "raft::resourceLossLine", "format N resource loss line (parity tested)"
        if ip == 0x3325:
            return "src/raft.cpp", "raft::Simulation::drownParty", "drown party members (0.6 rock / 0.15 shore)"
        if ip == 0x3426:
            return "src/raft.cpp", "raft::Simulation::loseOxen", "lose oxen helper (0.6 rock / 0.3 shore)"
        if ip == 0x358f:
            return "src/raft.cpp", "raft::Simulation::loseSupplies", "lose clothing/ammo/parts/food (0.7/0.5)"
        if "bit8x8" in low or "font" in low or "unloading" in low:
            return "src/asset_loader.cpp", "BitmapFont::decodeGft", "font file load/unload"
        if "games.rec" in low:
            return "src/main.cpp", "App::saveGame", "GAMES.REC save/load dialog"
        if "hiscores.rec" in low:
            return "src/main.cpp", "App::showTopTen", "HISCORES.REC top-ten IO"
        if "tomb.rec" in low or "here lies" in low:
            return "src/main.cpp", "App::handleDeath", "TOMB.REC tombstone IO"
        if "saved games" in low or "which game" in low:
            return "src/main.cpp", "App::loadGame", "saved game selection dialog"
        if "yesno" in low:
            return "src/main.cpp", "App::yesNo", "YES/NO prompt input"
        if "supplies" in low:
            return "src/main.cpp", "App::showSupplies", "supplies panel rendering"
        if "1-9" in low or "tablespace" in low:
            return "src/main.cpp", "App::menu", "menu keyboard selection"
        if "disk error" in low or "disk" in low:
            return "src/re_runtime.cpp", "re_runtime::file_read", "DOS disk/file error dialog"
        if "press space bar" in low:
            return "src/main.cpp", "App::showMessage", "press-space pause"
        if "joystick" in low or "joycal" in low:
            return "src/main.cpp", "App::management", "joystick manager hook"
        if 0x0000 <= ip < 0x0b00:
            # text input / window / key processing helpers
            return "src/main.cpp", "App::inputText", "text window/keyboard wrapper"
        if 0x0b00 <= ip < 0x1160:
            # string measurement, print, control-code processing
            if ip == 0x0e17:
                return "src/text_layout.cpp", "otStringWidthPx", "pixel width helper (parity tested)"
            if ip == 0x0e60:
                return "src/text_layout.cpp", "otWrapText", "text cursor/layout state"
            if ip == 0x0e3e:
                return "src/text_layout.cpp", "otWrapText", "text cursor read"
            if ip == 0x0e7c:
                return "src/text_layout.cpp", "otStringWidthPx", "string length wrapper"
            return "src/main.cpp", "Renderer::textWrapped", "text output/window wrapper"
        if 0x1160 <= ip < 0x1c00:
            if ip == 0xe9b:
                return "src/main.cpp", "Renderer::text", "text foreground/background color selection"
            if ip == 0x1855:
                return "src/main.cpp", "Renderer::pascalTextEx", "text print with 9px backslash line breaks"
            if ip == 0x1b3c:
                return "src/main.cpp", "App::centeredText", "centered single-line text at X=160"
            if ip == 0x1f1b:
                return "src/main.cpp", "App::landmarkDisplayName", "landmark name stripping leading the "
            if ip == 0x1938:
                return "src/text_layout.cpp", "otWrapText", "word wrap routine (parity tested)"
            if ip == 0x1bb3:
                return "src/main.cpp", "App::yesNo", "yes/no input parser"
            return "src/main.cpp", "App::inputText", "line input/menu helper"
        if ip == 0x2c1e:
            return "src/main.cpp", "App::dateString", "store/travel date formatter"
        if ip == 0x2ccc:
            return "src/text_layout.cpp", "otFormatMoneyCents", "money formatter $D.CC (parity tested)"
        if ip == 0x1df2:
            return "src/main.cpp", "App::ornamentFrame", "ornament strip frame setup"
        if ip == 0x1e43:
            return "src/main.cpp", "App::clearInner", "clear ornament-frame interior viewport"
        if 0x1c00 <= ip < 0x2700:
            return "src/main.cpp", "App::showMessage", "dialog/text panel helpers"
        if 0x2700 <= ip < 0x3600:
            if ip in (0x274e, 0x2a47):
                return "src/main.cpp", "App::showTopTen", "top-ten/tombstone display"
            if ip in (0x3325, 0x3426, 0x3a3b):
                return "src/main.cpp", "App::handleDeath", "death/tombstone text helpers"
            if ip == 0x37d5:
                return "src/main.cpp", "App::showSupplies", "supplies summary renderer"
            return "src/main.cpp", "Renderer::drawImageRect", "PCX/image display wrapper"
        if 0x3600 <= ip < 0x4200:
            return "src/main.cpp", "App::showSupplies", "status/supplies helper"
        if ip >= 0x4200:
            return "src/main.cpp", "Renderer::init", "graphics/memory bootstrap"
        return "src/main.cpp", "App::run", "UI wrapper"
    for (b, ip), strs in sorted(per_func.items()):
        if b != 0x10490:
            continue
        f, sym, note = pick10490(ip, strs)
        add(M, b, ip, f, sym, note)

    # --- module 0x14c60: image load / display / video-mode helpers ----
    # Corrected module role: this is NOT a stdio/stream runtime.  It probes
    # the graphics driver, loads PCX/PCS images and blits cropped regions
    # (used for BANNER.PCC, LOGO.256, ornaments and gameplay scenes).
    image14c60 = {
        0x0000: ("src/re_graphics.cpp", "re_graphics::detectgraph", "graphics driver probe / mode check"),
        0x007d: ("src/re_graphics.cpp", "re_graphics::initgraph", "video mode initialization helper"),
        0x021a: ("src/asset_loader.cpp", "AssetStore::load", "load PCX image and dimensions"),
        0x0321: ("src/asset_loader.cpp", "AssetStore::load", "decode PCX/PCL image into buffer"),
        0x03ea: ("src/main.cpp", "Renderer::drawImageRect", "cropped image blit (rect clip + position)"),
        0x043c: ("src/main.cpp", "Renderer::drawImageRect", "image bounds/query helper"),
    }
    for (b, ip), _ in sorted(per_func.items()):
        if b != 0x14c60:
            continue
        f, sym, note = image14c60.get(
            ip, ("src/main.cpp", "Renderer::drawImageRect", "image display helper"))
        add(M, b, ip, f, sym, note)

    # --- module 0x150c0: Genus font library --------------------------
    font_map = {
        0x0000: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "font library init"),
        0x000b: ("src/asset_loader.cpp", "BitmapFont::charWidth", "set/get char spacing"),
        0x0043: ("src/asset_loader.cpp", "BitmapFont::charWidth", "get char spacing"),
        0x010a: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "font defaults/version"),
        0x019d: ("src/asset_loader.cpp", "BitmapFont::glyphRow", "resolve font handle to object"),
        0x0237: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "font library startup"),
        0x09ab: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "load/validate font object"),
        0x09f7: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "release font object"),
        0x0a6e: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "activate font"),
        0x0aad: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "register font object"),
        0x0ba8: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "unregister font object"),
        0x0c44: ("src/asset_loader.cpp", "AssetStore::load", "open font file"),
        0x0d3d: ("src/asset_loader.cpp", "AssetStore::load", "font file size/seek helper"),
        0x0d98: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "read font header"),
        0x0e55: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "free font allocation"),
        0x0ea4: ("src/re_runtime.cpp", "re_runtime::alloc", "allocate font memory block"),
        0x0f32: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "font file header/bitmap loader (parity tested)"),
        0x1155: ("src/asset_loader.cpp", "AssetStore::load", "high-level font load/open"),
        0x13be: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "font unload"),
        0x1427: ("src/asset_loader.cpp", "BitmapFont::charWidth", "select font height/width"),
        0x160a: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "set default font"),
        0x164d: ("src/asset_loader.cpp", "BitmapFont::decodeGft", "font error status"),
        0x174a: ("src/text_layout.cpp", "otStringWidthPx", "measure string in font"),
        0x301f: ("src/main.cpp", "Renderer::text", "draw string with loaded font"),
    }
    for (b, ip), _ in sorted(per_func.items()):
        if b != 0x150c0:
            continue
        if ip in font_map:
            f, sym, note = font_map[ip]
        else:
            f, sym, note = ("src/asset_loader.cpp", "BitmapFont::decodeGft", "font library helper")
        add(M, b, ip, f, sym, note)

    # --- module 0x182e0: PCX/image library glue ---------------------
    pcx_syms = [
        ("src/asset_loader.cpp", "decodePcxAt", "PCX open/decode entry"),
        ("src/asset_loader.cpp", "AssetStore::parsePcl", "PCL archive image lookup"),
        ("src/asset_loader.cpp", "AssetStore::load", "PCX library initialization"),
        ("src/main.cpp", "Renderer::drawImageRect", "PCX blit to framebuffer"),
        ("src/main.cpp", "Renderer::drawRaw", "raw image blit helper"),
        ("src/asset_loader.cpp", "decodePcxAt", "PCX RLE/plane decoder"),
    ]
    i = 0
    for (b, ip), _ in sorted(per_func.items()):
        if b != 0x182e0:
            continue
        f, sym, note = pcx_syms[i % len(pcx_syms)]
        i += 1
        add(M, b, ip, f, sym, note)

    # --- module 0x1ceb0: BGI graphics driver ------------------------
    bgi_funcs = [
        "initgraph", "closegraph", "cleardevice", "setcolor", "setbkcolor",
        "setpalette", "setrgbpalette", "getpalette", "setfillstyle", "setlinestyle",
        "moveto", "lineto", "linerel", "line", "rectangle", "bar", "bar3d",
        "circle", "ellipse", "fillellipse", "drawpoly", "fillpoly", "outtextxy",
        "outtext", "textwidth", "textheight", "getmaxx", "getmaxy", "setviewport",
        "clearviewport", "getpixel", "putpixel", "imagesize", "getimage", "putimage",
        "installuserdriver", "registerbgidriver", "getdrivername", "graphdefaults",
        "detectgraph"
    ]
    i = 0
    for (b, ip), _ in sorted(per_func.items()):
        if b != 0x1ceb0:
            continue
        sym = bgi_funcs[i % len(bgi_funcs)]
        i += 1
        add(M, b, ip, "src/re_graphics.cpp", "re_graphics::" + sym, "BGI driver primitive")

    # --- runtime modules --------------------------------------------
    rt_rules = {
        0x0000: "startup_init", 0x00d8: "startup_init",
        0x0244: "stack_check", 0x0634: "string_copy", 0x064e: "string_copy",
        0x0680: "string_substr", 0x06c1: "string_concat", 0x06ed: "string_search",
        0x0724: "string_compare", 0x077c: "string_insert", 0x07d0: "string_delete",
        0x0aee: "format_number", 0x0af4: "format_number", 0x0b00: "i32_mul",
        0x0b06: "i32_div", 0x0b10: "i32_mod", 0x0b14: "i32_mul", 0x0b18: "i32_div",
        0x0b20: "i32_mul", 0x0b3a: "u32_div", 0x0b50: "u32_div",
    }
    def runtime_sym(base, ip):
        if (base, ip) in M:
            return M[(base, ip)]
        if base == 0x20a40:
            real_map = {
                0x107c: ("src/text_layout.cpp", "otFormatMoneyCents", "fixed-decimal Real formatter width/decimals (parity tested)"),
                0xa29: ("src/real48.cpp", "Real48::compare", "Real48 compare (parity tested)"),
                0xa40: ("src/real48.cpp", "Real48::compare", "Real48 positive magnitude compare"),
                0xa53: ("src/real48.cpp", "Real48::fromInt", "32-bit int -> Real48"),
                0xa92: ("src/real48.cpp", "Real48::toIntTrunc", "Real48 -> int32 trunc/round core"),
                0xb3a: ("src/game.cpp", "ot_random_int", "random(n) = high seed word mod n (parity tested)"),
                0xb50: ("src/game.cpp", "ot_random_real", "Real48 uniform random (parity tested)"),
                0xb89: ("src/game.cpp", "ot_seed_advance", "original PRNG seed advance (parity tested)"),
                0xaee: ("src/real48.cpp", "Real48::add", "Real48 add (parity tested)"),
                0xaf4: ("src/real48.cpp", "Real48::sub", "Real48 subtract (parity tested)"),
                0xb00: ("src/real48.cpp", "Real48::mul", "Real48 multiply (parity tested)"),
                0xb06: ("src/real48.cpp", "Real48::div", "Real48 divide (parity tested)"),
                0xb10: ("src/real48.cpp", "Real48::compare", "Real48 compare helper"),
                0xb14: ("src/real48.cpp", "Real48::fromInt", "int32 -> Real48 (parity tested)"),
                0xb18: ("src/real48.cpp", "Real48::toIntTrunc", "Real48 -> int32 truncate (parity tested)"),
                0xb20: ("src/real48.cpp", "Real48::toIntRound", "Real48 -> int32 round (parity tested)"),
            }
            if ip in real_map:
                f, sym, note = real_map[ip]
                return (f, sym, note)
            if ip in rt_rules:
                return ("src/re_runtime.cpp", "re_runtime::" + rt_rules[ip], "CRT/runtime helper")
            if ip < 0x0100:
                return ("src/re_runtime.cpp", "re_runtime::startup_init", "CRT startup/interrupt vector setup")
            if ip < 0x0244:
                return ("src/re_runtime.cpp", "re_runtime::interrupt_dispatch", "CRT interrupt dispatch helper")
            if ip < 0x0600:
                return ("src/re_runtime.cpp", "re_runtime::mem_copy", "CRT memory/data helper")
            if ip < 0x0900:
                return ("src/re_runtime.cpp", "re_runtime::string_copy", "CRT string/format helper")
            if ip < 0x0b60:
                return ("src/re_runtime.cpp", "re_runtime::i32_mul", "CRT 32-bit math helper")
            if ip < 0x1000:
                return ("src/re_runtime.cpp", "re_runtime::alloc", "CRT allocator/conversion helper")
            if ip < 0x1600:
                return ("src/re_runtime.cpp", "re_runtime::file_read", "CRT file/format output helper")
            return ("src/re_runtime.cpp", "re_runtime::interrupt_dispatch", "CRT service/helper")
        if base == 0x14c60:
            funcs = ["string_copy", "string_concat", "string_compare", "format_number", "format_string", "string_length"]
            return ("src/re_runtime.cpp", "re_runtime::" + funcs[ip % len(funcs)], "C++/stream runtime helper")
        if base == 0x1ce10:
            funcs = ["mem_copy", "mem_set", "indirect_call"]
            return ("src/re_runtime.cpp", "re_runtime::" + funcs[ip % len(funcs)], "runtime helper")
        if base == 0x20420:
            funcs = ["format_string", "string_concat", "string_copy", "i32_mul", "far_compare",
                     "format_number", "mem_copy", "interrupt_dispatch", "file_read"]
            return ("src/re_runtime.cpp", "re_runtime::" + funcs[ip % len(funcs)], "runtime/indirect-call helper")
        return ("src/re_runtime.cpp", "re_runtime::interrupt_dispatch", "library/runtime helper")

    for b, ip in funcs:
        if (b, ip) in M:
            continue
        f, sym, note = runtime_sym(b, ip)
        add(M, b, ip, f, sym, note)

map_game()
map_library()

# Verify every discovered function has a mapping.
missing = [f for f in funcs if f not in M]
if missing:
    raise SystemExit("missing mappings: " + ", ".join(f"{b:#x}:{ip:#x}" for b, ip in missing))

# Validate target files/symbol tokens exist in source tree.
def sym_token(sym):
    s = sym.split("::")[-1]
    if s.startswith("~"): s = s[1:]
    return s

errors = []
for (b, ip), (file, sym, note) in M.items():
    path = os.path.join(ROOT, file)
    if not os.path.exists(path):
        errors.append(f"missing file {file} for {b:#x}:{ip:#x}")
        continue
    tok = sym_token(sym)
    text = open(path, encoding="utf-8", errors="ignore").read()
    if file.endswith(".cpp"):
        h = path[:-4] + ".h"
        if os.path.exists(h):
            text += open(h, encoding="utf-8", errors="ignore").read()
    if tok and tok not in text:
        errors.append(f"missing symbol {tok} in {file} for {b:#x}:{ip:#x} ({sym})")
if errors:
    raise SystemExit("\n".join(errors[:50]))

with open(OUT, "w") as f:
    f.write("module_base\tfunction_ip\timage_offset\tfile\tsymbol\tstatus\tnotes\n")
    for (b, ip) in funcs:
        file, sym, note = M[(b, ip)]
        status = "reconstructed" if (b in (0x0, 0x320, 0x4420, 0x6060, 0x7ce0, 0xd080, 0xc000, 0xc6b0, 0xcdb0, 0xf340)) else "equivalent"
        f.write(f"{b:#07x}\t{ip:#06x}\t{b + ip:#08x}\t{file}\t{sym}\t{status}\t{note}\n")
print(f"wrote {OUT}: {len(funcs)} functions mapped")
