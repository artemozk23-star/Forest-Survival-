// =====================================================================
//  ЛЕС: ВЫЖИВАНИЕ  -  порт на C++ / SDL2 для Cxxdroid
//  Нужны библиотеки: SDL2 и SDL2-ttf (Меню -> Install Libraries)
// =====================================================================
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#if __has_include(<SDL2/SDL_ttf.h>)
#include <SDL2/SDL_ttf.h>
#else
#include <SDL_ttf.h>
#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;


// ---------- вектор ----------
struct V {
    float x = 0, y = 0;
    V() {}
    V(float a, float b) : x(a), y(b) {}
};
static inline V operator+(V a, V b) { return V(a.x + b.x, a.y + b.y); }
static inline V operator-(V a, V b) { return V(a.x - b.x, a.y - b.y); }
static inline V operator*(V a, float k) { return V(a.x * k, a.y * k); }
static inline V operator-(V a) { return V(-a.x, -a.y); }
static inline float vlen(V a) { return sqrtf(a.x * a.x + a.y * a.y); }
static inline float vdist(V a, V b) { return vlen(a - b); }
static inline V vnorm(V a) {
    float l = vlen(a);
    return l > 0 ? V(a.x / l, a.y / l) : V(0, 0);
}
static inline V vrot(V a, float deg) {
    float r = deg * 3.14159265f / 180.0f, c = cosf(r), s = sinf(r);
    return V(a.x * c - a.y * s, a.x * s + a.y * c);
}
static inline V toward(V a, V b, float speed) {
    V d = b - a;
    if (vlen(d) < 1) return V(0, 0);
    return vnorm(d) * speed;
}
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// ---------- случайные числа ----------
static mt19937 rng(20260101u);
static int rnd(int a, int b) { return uniform_int_distribution<int>(a, b)(rng); }
static float rndf(float a, float b) { return uniform_real_distribution<float>(a, b)(rng); }
static bool chance(float p) { return rndf(0.0f, 1.0f) < p; }

static string fmt(const char* f, ...) {
    char buf[600];
    va_list ap;
    va_start(ap, f);
    vsnprintf(buf, sizeof buf, f, ap);
    va_end(ap);
    return string(buf);
}

// ---------- цвет и прямоугольник ----------
struct Col {
    Uint8 r, g, b, a;
};
static inline Col C(int r, int g, int b, int a = 255) { return Col{(Uint8)r, (Uint8)g, (Uint8)b, (Uint8)a}; }
struct Rc {
    int x, y, w, h;
};
static inline bool inRc(float px, float py, const Rc& r) { return px >= r.x && px <= r.x + r.w && py >= r.y && py <= r.y + r.h; }

// ---------- два языка ----------
struct Pr {
    const char* ru;
    const char* en;
};
static int LANG = 0;  // 0 = русский, 1 = английский
static const char* L(const Pr& p) { return LANG == 0 ? p.ru : p.en; }

static const unordered_map<string, Pr> STR = {
    {"title", {"ЛЕС: ВЫЖИВАНИЕ", "FOREST SURVIVAL"}},
    {"subtitle", {"остров, пещеры и тайны", "island, caves and secrets"}},
    {"play", {"ИГРАТЬ", "PLAY"}},
    {"continue", {"ПРОДОЛЖИТЬ", "CONTINUE"}},
    {"new", {"НОВАЯ ИГРА", "NEW GAME"}},
    {"howto", {"КАК ИГРАТЬ", "HOW TO PLAY"}},
    {"lang", {"Язык: Русский", "Language: English"}},
    {"quit", {"ВЫХОД", "QUIT"}},
    {"tap_back", {"Коснись экрана, чтобы вернуться", "Tap the screen to go back"}},
    {"help0", {"Коснись левой части экрана, и появится джойстик.", "Touch the left side of the screen to get a joystick."}},
    {"help1", {"АТАКА бьёт или стреляет, СМЕНА меняет оружие.", "ATK hits or shoots, SW switches weapons."}},
    {"help2", {"Руби деревья и неси дрова к костру, чтобы он не погас.", "Chop trees and bring wood to the fire so it keeps burning."}},
    {"help3", {"Ночью приходят аборигены, костёр их отпугивает. У их хижин можно найти припасы.", "Natives come at night, the fire scares them. Their huts hold supplies."}},
    {"help4", {"В пещерах живут мутанты и спрятано оружие.", "Mutants live in the caves and weapons are hidden there."}},
    {"help5", {"Ешь зайцев, оленей и рыбу, чтобы лечиться.", "Eat rabbits, deer and fish to heal."}},
    {"help6", {"Не плыви далеко в океан, там акулы!", "Do not swim far into the ocean, there are sharks!"}},
    {"help7", {"Найди базу в горе и реши, кого спасти.", "Find the base in the mountain and decide who to save."}},
    {"hud", {"Здоровье %d   Дерево %d   Костёр %d   Убито %d", "HP %d   Wood %d   Fire %d   Kills %d"}},
    {"island", {"Остров", "Island"}},
    {"ocean", {"Океан", "Ocean"}},
    {"day", {"День", "DAY"}},
    {"night", {"Ночь", "NIGHT"}},
    {"weapon", {"Оружие: %s", "Weapon: %s"}},
    {"found_w", {"Найдено оружие: %s!", "Found: %s!"}},
    {"plane_med", {"В самолёте нашлись аптечка (+30 здоровья) и обычный топор!", "Found a first aid kit +30 HP and a regular axe in the plane!"}},
    {"crater_sup", {"Припасы в воронке! Дрова: +10", "Found supplies in the crater! +10 wood"}},
    {"fly", {"Над островом пролетает самолёт! Найди базу в горе.", "A plane is flying over the island! Find the base in the mountain."}},
    {"timmy_ok", {"Тимми с тобой! Отведи его на базу в горе.", "Timmy is with you! Take him to the mountain base."}},
    {"boss_first", {"Сначала победи монстра!", "Defeat the monster first!"}},
    {"boss_dead", {"Монстр повержен! На полу лежит мёртвая девочка.", "The monster is dead! A dead girl lies on the floor."}},
    {"hut_wood", {"В хижине нашлись дрова: +%d", "Found wood in the hut: +%d"}},
    {"hut_heal", {"В хижине нашлась еда: +%d здоровья", "Found food in the hut: +%d HP"}},
    {"sharks", {"Акулы! Плыви к берегу!", "Sharks! Swim back to shore!"}},
    {"ate", {"Съел: %s (+%d здоровья)", "Ate %s +%d HP"}},
    {"with_timmy", {"Тимми с тобой", "Timmy is with you"}},
    {"boss_name", {"МОНСТР", "MONSTER"}},
    {"only_one", {"Спасти можно только ОДНОГО!", "Only ONE can be saved!"}},
    {"plane_over", {"Над островом самолёт.", "A plane is overhead."}},
    {"bring", {"Сначала приведи Тимми.", "Bring Timmy here first."}},
    {"save_plane", {"СПАСТИ САМОЛЁТ", "SAVE PLANE"}},
    {"save_timmy", {"СПАСТИ ТИММИ", "SAVE TIMMY"}},
    {"dead", {"Ты погиб.", "You died."}},
    {"dead_norm", {"Коснись экрана, чтобы возродиться. Все вещи остались при тебе.", "Tap to respawn. Your items are safe."}},
    {"dead_hard", {"Коснись экрана: ты возродишься без вещей. Добеги до места гибели и забери свой мешок.", "Tap to respawn without items and run back to where you died to get your bag."}},
    {"dead_core", {"Хардкор: у тебя была одна жизнь. Коснись экрана, чтобы выйти в меню и начать новую игру.", "Hardcore: you had one life. Tap to go to the menu and start a new game."}},
    {"diff_title", {"СЛОЖНОСТЬ", "DIFFICULTY"}},
    {"df0", {"ОБЫЧНАЯ", "NORMAL"}},
    {"df1", {"СЛОЖНАЯ", "HARD"}},
    {"df2", {"ХАРДКОРНАЯ", "HARDCORE"}},
    {"df3", {"МИРНЫЙ РЕЖИМ", "PEACEFUL"}},
    {"dfd0", {"Обычные враги, вещи сохраняются", "Normal enemies, items are kept"}},
    {"dfd1", {"Враги вдвое сильнее; после смерти вещи остаются в мешке", "Enemies x2, no items after death"}},
    {"dfd2", {"Враги вдвое сильнее, жизнь только одна", "Enemies x2, one life only"}},
    {"dfd3", {"Враги полностью отключены", "Enemies are fully disabled"}},
    {"resp_norm", {"Ты возродился. Все вещи при тебе.", "You respawned. Your items are safe."}},
    {"resp_hard", {"Ты возродился без вещей! Добеги до места гибели: там твой мешок.", "You respawned without items! Run to where you died: your bag is there."}},
    {"bag_got", {"Ты забрал свои вещи!", "You recovered your items!"}},
    {"again", {"Коснись экрана, чтобы начать заново", "Tap to play again"}},
    {"timmy", {"Тимми", "Timmy"}},
    {"atk", {"АТАКА", "ATK"}},
    {"sw", {"СМЕНА", "SW"}},
    {"mo", {"МОЛОТОВ", "MOLOTOV"}},
    {"no_molo", {"Нет коктейлей Молотова!", "No Molotov cocktails!"}},
    {"found_molo", {"Найдены коктейли Молотова: +%d", "Found Molotov cocktails: +%d"}},
    {"hut_molo", {"В хижине нашёл коктейли Молотова: +%d", "Found Molotov cocktails in the hut: +%d"}},
    {"berries", {"Съел ягоды (+6 здоровья)", "Ate berries: +6 HP"}},
    {"plane2", {"Нашёл вторую часть самолёта! Аптечка (+20 здоровья) и коктейли Молотова: +3", "Second plane part! First aid +20 HP and Molotov cocktails +3"}},
    {"help8", {"Кусты с ягодами лечат. Коктейли Молотова нужно бросать: враги горят!", "Berry bushes heal. Throw Molotov cocktails to set enemies on fire!"}},
    {"help9", {"У лука и пистолета свои боеприпасы. Стрелы можно подобрать с убитых, патроны нет. С мини-боссов падает броня.", "Bow and pistol need ammo. Arrows can be picked up from kills, bullets cannot. Mini-bosses drop armor."}},
    {"arrows", {"Стрелы", "Arrows"}},
    {"bullets", {"Патроны", "Bullets"}},
    {"no_arrows", {"Нет стрел!", "No arrows!"}},
    {"no_bullets", {"Нет патронов!", "No bullets!"}},
    {"found_arrows", {"Найдены стрелы: +%d", "Found arrows: +%d"}},
    {"found_bullets", {"Найдены патроны: +%d", "Found bullets: +%d"}},
    {"got_arrows", {"Подобрал стрелы: +%d", "Picked up arrows: +%d"}},
    {"got_armor", {"Надел броню: +%d", "Armor equipped: +%d"}},
    {"armor_drop", {"С мини-босса выпала броня!", "The mini-boss dropped armor!"}},
    {"sound_on", {"Звук: вкл", "Sound: on"}},
    {"sound_off", {"Звук: выкл", "Sound: off"}},
    {"loading", {"Загрузка звука...", "Loading sound..."}},
    {"it_climb", {"Альпинистский топор", "Climbing axe"}},
    {"it_scuba", {"Акваланг", "Scuba gear"}},
    {"it_rocks", {"Камни: %d", "Stones: %d"}},
    {"got_climb", {"Нашёл альпинистский топор! Теперь можно подниматься по скальным стенам.", "Found a climbing axe! You can climb the cliff now."}},
    {"got_scuba", {"Нашёл акваланг! Теперь можно нырять.", "Found scuba gear! You can dive now."}},
    {"need_climb", {"Стена слишком крутая. Нужен альпинистский топор!", "The cliff is too steep. You need a climbing axe!"}},
    {"need_scuba", {"Здесь вода. Нужен акваланг!", "Water ahead. You need scuba gear!"}},
    {"need_gate", {"Ворота закрыты. Найди способ их открыть!", "The gate is closed. Find a way to open it!"}},
    {"got_stone", {"Подобрал камень (всего: %d)", "Picked up a stone: %d"}},
    {"slot", {"Камень уложен: %d из 3", "Stone placed: %d of 3"}},
    {"gate_open", {"Ворота открываются!", "The gate is opening!"}},
    {"found_med", {"Аптечка: +%d здоровья", "First aid kit: +%d HP"}},
    {"found_ammo", {"Найдены стрелы (+%d) и патроны (+%d)", "Found arrows +%d and bullets +%d"}},
    {"note", {"Рисунок Тимми", "Timmy's drawing"}},
    {"cliff", {"ОБРЫВ", "CLIFF"}},  // больше не рисуется на экране
    {"lever", {"РЫЧАГ", "LEVER"}},
    {"help10", {"В пещерах есть загадки: ищи рисунки Тимми, они подсказывают путь.", "Caves have puzzles: look for Timmy's drawings, they show the way."}},
    {"help11", {"Следи за голодом, жаждой и силами: ешь, пей из озёр и не беги без передышки. Батончики и газировка лежат в инвентаре и спасают, если станет совсем плохо.", "Watch hunger, thirst and stamina: eat, drink from lakes and do not sprint nonstop. Snack bars and soda are kept in your inventory and save you when things get critical."}},
    {"tap", {"Нажми!", "Tap!"}},
    {"tap_close", {"Нажми, чтобы закрыть", "Tap to close"}},
    {"tired", {"Нет сил! Отдохни.", "Out of breath! Rest."}},
    {"hungry", {"Ты проголодался...", "You are hungry..."}},
    {"thirsty", {"Тебя мучает жажда...", "You are thirsty..."}},
    {"drink", {"Пьёшь воду", "Drinking water"}},
    {"got_card", {"Нашёл ключ-карту у одного из тел!", "Found a keycard on one of the bodies!"}},
    {"need_card", {"Дверь заперта. Нужна ключ-карта!", "The door is locked. You need a keycard!"}},
    {"need_gold", {"Дверь заперта. Нужна золотая ключ-карта!", "The door is locked. You need the golden keycard!"}},
    {"door_open", {"Дверь открывается!", "The door opens!"}},
    {"it_card", {"Ключ-карта", "Keycard"}},
    {"it_gold", {"Золотая ключ-карта", "Golden keycard"}},
    {"it_girl", {"Несёшь девочку", "Carrying the girl"}},
    {"girl_pick", {"Ты берёшь мёртвую девочку. Отнеси её к алтарю.", "You pick up the dead girl. Take her to the altar."}},
    {"altar_reject", {"Алтарь отверг её: она не подходит! Из него выпала золотая ключ-карта.", "The altar rejects her. She is not right! A golden keycard falls out of it."}},
    {"timmy_sleep", {"Тимми лежит без сознания. Алтарь требует жертву.", "Timmy lies unconscious. The altar demands a sacrifice."}},
    {"cold_warn", {"Холодно! Найди костёр или уйди с мороза.", "It is freezing! Find a fire or leave the cold."}},
    {"help12", {"В зимнем биоме смертельно холодно: долго там не стой, грейся у костров. Ночью на улице тоже холодно, но слабее. Замёрзшие реки и озёра выдерживают: по льду можно ходить и бегать, но бег оставляет трещины.", "The winter biome is deadly cold: do not stay long, warm up by the fires. It is cold outdoors at night too, but milder. Frozen rivers and lakes hold your weight: you can walk and run on the ice, but running leaves cracks."}},
    {"settings", {"НАСТРОЙКИ", "SETTINGS"}},
    {"music", {"Музыка: %d", "Music: %d"}},
    {"sfx", {"Звуки: %d", "Sounds: %d"}},
    {"gfx", {"Графика: %s", "Graphics: %s"}},
    {"ui", {"Размер кнопок: %s", "Button size: %s"}},
    {"fps_on", {"Показывать FPS: да", "Show FPS: yes"}},
    {"fps_off", {"Показывать FPS: нет", "Show FPS: no"}},
    {"back", {"НАЗАД", "BACK"}},
    {"gfx_hint", {"Низкая графика ускоряет игру на слабых телефонах", "Low graphics make the game faster on weak phones"}},
    {"set_tip", {"Громкость: нажимай левую или правую часть кнопки", "Volume: tap the left or right part of the button"}},
    {"acorns", {"Желуди", "Acorns"}},
    {"no_acorns", {"Нет желудей!", "No acorns!"}},
    {"no_drink", {"Эту воду пить нельзя!", "You cannot drink this water!"}},
    {"lore_title", {"Записка из вертолёта", "Note from the helicopter"}},
    {"lore_note", {"Если ты читаешь это, значит, ты добрался до дна воронки. Мы — экипаж спасательного вертолёта. Над этим островом падают самолёты: в горе спрятана секретная лаборатория, её реакторы высасывают всю энергию, и аварийный маяк почти не светит, поэтому пилоты теряют курс. В лаборатории учёные пытались спасти умирающих детей. Опыт вышел из-под контроля: девочка-пациент изменилась и стала монстром, а следом появились мутанты, которые теперь охраняют базу. Наш вертолёт упал, когда отказали приборы. Найди базу в горе, победи монстра и реши: отдать аварийную энергию маяку, чтобы спасти самолёт, или алтарю, чтобы спасти мальчика Тимми. Энергии хватит только на что-то одно.", "If you are reading this, you made it to the bottom of the crater. We are the crew of a rescue helicopter. Planes keep falling over this island: a secret laboratory is hidden in the mountain, its reactors drain all the power, the emergency beacon barely shines, and pilots lose their way. The scientists there tried to save dying children. The experiment went out of control: a girl patient changed and became the monster, and mutants followed and now guard the base. Our helicopter fell when the instruments failed. Find the base in the mountain, defeat the monster and choose: give the emergency power to the beacon to save the plane, or to the altar to save the boy Timmy. There is only enough for one."}},
    {"it_lighter", {"Зажигалка", "Lighter"}},
    {"it_bar", {"Батончик", "Snack bar"}},
    {"it_soda", {"Газировка", "Soda"}},
    {"found_snack", {"Найдены батончики (+%d) и газировка (+%d): они лежат в инвентаре", "Found snack bars +%d and soda +%d (kept in inventory)"}},
    {"used_bar", {"Съел батончик: +15 здоровья, +35 сытости", "Ate a snack bar: +15 HP, +35 food"}},
    {"used_soda", {"Выпил газировку: +10 здоровья, жажда утолена на 40", "Drank soda: +10 HP, +40 water"}},
    {"auto_bar", {"Спасён! Батончик из инвентаря съеден автоматически", "Saved! A snack bar from your inventory was eaten automatically"}},
    {"auto_soda", {"Спасён! Газировка из инвентаря выпита автоматически", "Saved! Soda from your inventory was drunk automatically"}},
    {"snack_full", {"Все шкалы уже заполнены", "All bars are already at 100%"}},
    {"it_stealth", {"Скрытная броня", "Stealth armor"}},
    {"stealth_drop", {"С варана выпала скрытная броня!", "The monitor lizard dropped stealth armor!"}},
    {"got_stealth", {"Надел скрытную броню: +%d (враги и звери замечают тебя хуже)", "Stealth armor equipped: +%d (enemies and animals notice you less)"}},
    {"found_flares", {"Найдены патроны для сигнального пистолета: +%d", "Found flare gun cartridges: +%d"}},
    {"spray_empty", {"Лак закончился", "The hair spray is empty"}},
    {"spray_left", {"Лак: %.1f с", "Spray: %.1f s"}},
    {"it_flash", {"Фонарик", "Flashlight"}},
    {"chat_empty", {"Здесь будут появляться события игры", "Game events will appear here"}},
    {"htab0", {"Управление", "Controls"}},
    {"htab1", {"Выживание", "Survival"}},
    {"htab2", {"Враги и звери", "Foes & animals"}},
    {"htab3", {"Оружие", "Weapons"}},
    {"htab4", {"Снаряжение", "Gear"}},
    {"htab5", {"Пещеры", "Caves"}},
    {"htab6", {"Погода", "Weather"}},
    {"htab7", {"Советы", "Tips"}},
    {"hbody0", {"Коснись левой части экрана, и появится джойстик: веди им героя. Сильный наклон джойстика включает бег, но бег тратит выносливость (зелёная шкала).\nКнопка АТАКА бьёт ближним оружием или стреляет, кнопка СМЕНА меняет оружие, кнопка броска кидает молотов или взрывчатку.\nВ правом верхнем углу: пауза, рюкзак с инвентарём, зажигалка и (когда найден) фонарик. В инвентаре выбирают оружие и снаряды, включают свет, едят батончик и пьют газировку.\nСундуки, предметы и записки подбираются, когда просто подходишь к ним. Пузырь слева от зажигалки включает и скрывает журнал событий: все сообщения игры сохраняются в нём, а проведя пальцем по журналу, можно пролистать старые записи.", "Touch the left side of the screen to get a joystick and steer the hero. Pushing it far makes you sprint, but sprinting drains stamina (the green bar).\nThe ATK button hits or shoots, SW switches weapons, and the throw button throws a Molotov or explosive.\nIn the top right corner: pause, the backpack with your inventory, the lighter and (once found) the flashlight. In the inventory you choose weapons and ammo, switch lights on, eat a snack bar and drink soda.\nChests, items and notes are picked up simply by walking up to them. The speech bubble left of the lighter shows or hides the event log: every game message is kept in it, and you can swipe over the log to scroll through older entries."}},
    {"hbody1", {"Следи за шкалами: здоровье (красная), броня (синяя), голод, жажда и выносливость. Ешь добычу (зайцы, олени, еноты, птицы, рыбы, вараны) и пей из озёр, иначе здоровье начнёт падать.\nКостёр нужно кормить деревом: руби деревья и неси дрова к огню. В костёр кладётся ровно столько брёвен, сколько нужно до 100%. Он отпугивает ночных аборигенов и греет, когда холодно.\nБатончики и газировка лежат в инвентаре. Их можно съесть в любой момент, пока хоть одна шкала не полна, а если ты на грани смерти, они сработают сами.\nЕсли здоровье упало ниже 50, включается адреналин: несколько секунд выносливость бесконечна, потом он перезаряжается.\nНе плыви далеко в океан: там акулы.", "Watch your bars: health (red), armor (blue), hunger, thirst and stamina. Eat your catch (rabbits, deer, raccoons, birds, fish, monitor lizards) and drink from the lakes, or your health will start to drop.\nThe campfire needs wood: chop trees and bring logs to the fire. It takes exactly as many logs as needed to reach 100%. It scares away the native raiders at night and keeps you warm in the cold.\nSnack bars and soda are kept in the inventory. You can use them any time at least one bar is not full, and if you are about to die they trigger on their own.\nIf your health falls below 50, adrenaline kicks in: stamina is infinite for a few seconds, then it has to recharge.\nDo not swim far out into the ocean: there are sharks."}},
    {"hbody2", {"Днём остров спокоен, а ночью приходят аборигены: каждые два дня они становятся крепче. Мутанты живут в пещерах и тёмных местах, они сильнее и злее.\nЗайцы и олени убегают, еноты и рыбки дают еду. Рыбки в прудах разноцветные. Птицы сидят и летают по острову: их можно убить только дальним оружием, ближний бой по ним не попадает.\nВараны греются у рек. С варана с шансом 65% падает скрытная броня: она показывается в шкале брони зелёным цветом и снижает твою заметность. Чем больше зелёной брони, тем хуже тебя замечают враги и животные.\nС черепах падает панцирь (обычная броня), мини-боссы тоже роняют броню. Аборигены у хижин не стоят на месте: они ходят по своей территории, даже когда ты невидим, а ночные враги, потеряв тебя из виду, идут к горящему костру и патрулируют вокруг него. На берегу стоят поселения из трёх хижин на сваях. Враги больше не бьют касанием: они замахиваются, и перед ударом видна красная зона, так что отходи вовремя. Мини-боссы бьют сильнее, с разбега таранят и выпускают маленьких личинок. Главный босс бьёт кулаком и топает, посылая ударную волну.", "By day the island is calm, and at night native raiders come: they get tougher every two days. Mutants live in caves and dark places and are stronger and meaner.\nRabbits and deer run away, raccoons and fish give food. The fish in the ponds come in many colors. Birds perch and fly around the island: only ranged weapons can kill them, melee attacks cannot hit them.\nMonitor lizards bask by the rivers. A lizard has a 65% chance to drop stealth armor: it shows in the armor bar in green and makes you harder to notice. The more green armor you have, the worse enemies and animals notice you.\nTurtles drop a shell (regular armor), and mini-bosses drop armor too. Natives by their huts keep walking around their territory even when you are invisible, and night enemies that lose sight of you head for the burning campfire and patrol around it. Settlements of three stilt huts stand along the shore. Enemies no longer hurt you by touching: they wind up, a red zone shows before the strike, so step away in time. Mini-bosses hit harder, ram you at speed and release small larvae. The main boss punches and stomps, sending out a shockwave."}},
    {"hbody3", {"Кулаки всегда с тобой. Топоры, катана и мачете бьют вблизи: мачете наносит большой урон, но у него маленькая дальность. Бензопила не устаёт.\nЛук и арбалет стреляют стрелами: арбалет слабее, но перезаряжается заметно быстрее (он есть только в Хардкоре). Пистолету нужны патроны, рогатке жёлуди, ракетнице сигнальные патроны.\nЛак для волос работает как огнемёт: пока держишь атаку, он поджигает врагов перед тобой. Топлива ровно на 10 секунд, оно не восполняется, поэтому береги его. Лак лежит в одной из пещер.\nМолотов и взрывчатка бросаются кнопкой броска. Оружие спрятано в сундуках пещер, в хижинах, в самолёте и у вертолёта на дне воронки. Копьё лежит в береговых хижинах: урон 20, большая дальность и быстрые удары.", "Your fists are always with you. Axes, the katana and the machete hit up close: the machete does big damage but has a short reach. The chainsaw never tires you out.\nThe bow and the crossbow shoot arrows: the crossbow is weaker but reloads much faster (it exists only on Hardcore). The pistol needs bullets, the slingshot acorns, the flare gun flares.\nThe hair spray works like a flamethrower: while you hold attack, it sets enemies in front of you on fire. It has fuel for exactly 10 seconds and never refills, so save it. It lies in one of the caves.\nMolotovs and explosives are thrown with the throw button. Weapons are hidden in cave chests, in huts, in the plane and by the helicopter at the crater bottom. The spear lies in the coastal huts: damage 20, long reach and fast strikes."}},
    {"hbody4", {"Зажигалка светит рядом с тобой и разгоняет туман. Включай её кнопкой в углу экрана.\nФонарик лежит прямо на полу в пещере у самолёта. Его луч светит конусом туда, куда ты смотришь и идёшь, и отлично освещает пещеры и ночную дорогу. Включается кнопкой рядом с зажигалкой или в инвентаре.\nАльпинистский топор позволяет подниматься по скалам, акваланг позволяет нырять в подземную воду. Ключи открывают двери базы, а камни нужны, чтобы открыть ворота рычагом.\nБроня принимает удары на себя. Зелёная скрытная броня не защищает, но делает тебя менее заметным. На сложных режимах вещи после гибели остаются в мешке на месте смерти.", "The lighter lights up the area around you and pushes the fog back. Turn it on with the button in the corner of the screen.\nThe flashlight lies right on the floor in the cave by the plane. Its beam is a cone that shines where you look and walk, lighting up caves and the night road. Switch it on with the button next to the lighter or in the inventory.\nThe climbing axe lets you climb rocks, the scuba gear lets you dive into underground water. Keys open the base doors, and stones are needed to open the gate with the lever.\nArmor takes hits for you. Green stealth armor does not protect, but makes you harder to notice. On hard modes your things stay in a bag where you died."}},
    {"hbody5", {"Входы в пещеры спрятаны по всему острову, рядом с ними лежат большие камни. Внутри темно: помогут зажигалка и фонарик. В пещерах живут мутанты, а на стенах горят факелы.\nВ сундуках лежат оружие, аптечки, молотов, патроны, батончики и газировка. В залах пещер встречается жуткий декор: черепа, мёртвые тела и камни. Он не мешает проходу. Тоннели пещер извилистые, с ответвлениями и подводными ходами; по отвесным стенам с альпинистским топором медленно ползут вверх и вниз.\nНа дне воронки лежит разбитый вертолёт: рядом мачете, припасы и записка экипажа.\nНайди базу в горе, победи монстра и реши, кого спасти: самолёт или мальчика Тимми.", "Cave entrances are hidden all over the island, with big rocks lying next to them. It is dark inside: the lighter and the flashlight help. Mutants live in the caves and torches burn on the walls.\nChests hold weapons, first aid kits, Molotovs, ammo, snack bars and soda. The cave halls hold creepy decor: skulls, dead bodies and rocks. It does not block your way. Cave tunnels twist and branch, with underwater passages; with the climbing axe you slowly crawl up and down sheer rock walls.\nA crashed helicopter lies at the bottom of the crater: a machete, supplies and the crew's note are next to it.\nFind the base in the mountain, defeat the monster and decide who to save: the plane or the boy Timmy."}},
    {"hbody6", {"Погода меняется сама и может идти даже ночью.\nВетер: по карте летят белые полосочки потоков воздуха и слышен шум ветра.\nДождь: весь экран слегка сереет, идут капли и слышен шум дождя.\nГроза: сильное потемнение (почти как ночью, но чуть светлее), туман даже днём, ливень и сильный ветер. Время от времени сверкают молнии со вспышками и раскатами грома.\nВ зимнем биоме вместо дождя идёт снегопад, а при ветре бушует метель; на выходе из биома они плавно сменяются обычной погодой. Погода бывает только на поверхности, в пещерах её нет.", "The weather changes on its own and can even go on at night.\nWind: white streaks of air fly across the map and you hear the wind.\nRain: the whole screen turns slightly gray, raindrops fall and you hear the rain.\nStorm: heavy darkening (almost like night, but a bit lighter), fog even by day, pouring rain and strong wind. Lightning flashes now and then, with thunder rolls.\nIn the winter biome snow falls instead of rain, and wind turns into a blizzard; when you leave the biome they fade smoothly back to the usual island weather. Weather happens only on the surface, not in caves."}},
    {"hbody7", {"В первый день руби деревья и разведи большой костёр: до ночи нужны брёвна.\nНочью держись у костра или держи оружие наготове: аборигены нападают толпами.\nНе трать батончики зря: они спасут тебя, когда здоровье станет критически низким.\nВ грозу и ночью берегись тумана: достань фонарик. Лак для волос оставь на самый тяжёлый бой.\nОхоться на варанов ради скрытной брони: с её запасом враги замечают тебя всё хуже.\nСобирай оружие и припасы в пещерах: за это дают достижения, их список в главном меню.", "On the first day chop trees and build a big campfire: you need logs before night.\nAt night stay by the fire or keep your weapon ready: the raiders attack in crowds.\nDo not waste snack bars: they will save you when your health gets critically low.\nIn a storm and at night beware of the fog: take out the flashlight. Save the hair spray for the toughest fight.\nHunt monitor lizards for stealth armor: the more of it you have, the worse enemies notice you.\nCollect weapons and supplies in the caves: they earn achievements, listed in the main menu."}},
    {"hl_joy", {"Джойстик", "Joystick"}},
    {"hl_atk", {"Атака", "Attack"}},
    {"hl_sw", {"Смена", "Switch"}},
    {"hl_mo", {"Бросок", "Throw"}},
    {"hl_hud", {"Сверху: пауза, рюкзак, зажигалка, фонарик, чат", "Top: pause, backpack, lighter, flashlight, chat"}},
    {"hl_native", {"Абориген", "Native"}},
    {"hl_mutant", {"Мутант", "Mutant"}},
    {"hl_axe", {"Альпинистский топор", "Climbing axe"}},
    {"hl_scuba", {"Акваланг", "Scuba gear"}},
    {"hl_wind", {"Ветер", "Wind"}},
    {"hl_rain", {"Дождь", "Rain"}},
    {"hl_storm", {"Гроза", "Storm"}},
    {"hl_adr", {"Адреналин", "Adrenaline"}},
    {"hl_beam", {"Луч фонарика", "Flashlight beam"}},
    {"h_back", {"НАЗАД", "BACK"}},
    {"got_flash", {"Нашёл фонарик! Включи его кнопкой рядом с зажигалкой или в инвентаре.", "Found a flashlight! Turn it on with the button next to the lighter or in the inventory."}},
    {"adrenaline", {"Адреналин! Несколько секунд выносливость не кончается", "Adrenaline! Infinite stamina for a few seconds"}},
    {"li_on", {"ВКЛ", "ON"}},
    {"li_off", {"ВЫКЛ", "OFF"}},
    {"ach", {"ДОСТИЖЕНИЯ", "ACHIEVEMENTS"}},
    {"ach_got", {"Достижение получено!", "Achievement unlocked!"}},
    {"ach_open", {"ОТКРЫТО", "UNLOCKED"}},
    {"ach_closed", {"ЗАКРЫТО", "LOCKED"}},
    {"df4", {"СЕКРЕТНАЯ", "SECRET"}},
    {"dfd4", {"Все предметы на карте и чит-меню", "All items on the map and a cheat menu"}},
    {"df_locked", {"Пройди игру, чтобы открыть!", "Finish the game to unlock!"}},
    {"cheat_btn", {"ЧИТЫ", "CHEATS"}},
    {"cat_text", {"Ты нашёл предмет от разработчика! (Пасхалка.) Это самое милое, что есть на острове...", "You found an item from the developer! (Easter egg). The cutest thing on the island..."}},
    {"inv_title", {"ИНВЕНТАРЬ", "INVENTORY"}},
    {"inv_weapons", {"Оружие", "Weapons"}},
    {"inv_items", {"Предметы (нажми на метательное, чтобы выбрать)", "Items (tap a throwable to select it)"}},
    {"inv_close", {"ЗАКРЫТЬ", "CLOSE"}},
    {"inv_dmg", {"Урон %d", "Damage %d"}},
    {"ex", {"ВЗРЫВ", "BLAST"}},
    {"it_molo", {"Коктейль Молотова", "Molotov"}},
    {"it_expl", {"Взрывчатка", "Explosive"}},
    {"it_flares", {"Сигнальные патроны", "Flares"}},
    {"it_wood", {"Дерево", "Wood"}},
    {"it_armor", {"Броня", "Armor"}},
    {"no_flares", {"Нет сигнальных патронов!", "No flares!"}},
    {"found_expl", {"Найдена взрывчатка: +%d", "Found explosives: +%d"}},
    {"hut_expl", {"В хижине нашёл взрывчатку: +%d", "Found explosives in the hut: +%d"}},
    {"found_flare", {"Найден сигнальный пистолет! В нём 4 патрона, береги их.", "Found a flare gun! 4 flares - there are no more."}},
    {"found_acorns", {"Найдены желуди: +%d", "Found acorns: +%d"}},
    {"shell_drop", {"С черепахи выпал панцирь!", "The turtle dropped its shell!"}},
    {"got_shell", {"Надел панцирь: броня +%d", "Shell armor: +%d"}},
    {"help13", {"Пляж: ползают черепахи (панцирь даёт защиту). В море есть яхта с припасами, а на берегу стоят грузовые контейнеры. Рогатка стреляет желудями, они лежат по всей карте. По острову летают птицы: их достанет только дальнее оружие. У рек живут вараны, с них может упасть зелёная скрытная броня: чем её больше, тем хуже тебя замечают. Мачете лежит у вертолёта на дне воронки, а лак для волос (огнемёт на 10 секунд) спрятан в одной из пещер.", "Beach: turtles crawl here (their shell gives protection). Out at sea there is a yacht with supplies, and cargo containers stand on the shore. The slingshot shoots acorns that lie all over the map. Birds fly around the island: only ranged weapons can hit them. Monitor lizards live by the rivers and may drop green stealth armor: the more you have, the less you are noticed. A machete lies by the helicopter at the crater bottom, and a hair spray (a 10-second flamethrower) is hidden in one of the caves."}},
};

static const char* T(const char* key) {
    auto it = STR.find(key);
    if (it == STR.end()) return key;
    return L(it->second);
}
// ---------- параметры мира ----------
static const int WORLD = 4000, BEACH = 150, OCEAN = 1000, CW = 1400, CH = 1000, SNOW_Y = 1400;
static const V SPAWN(2000, 2500), FIRE_P(2090, 2500), PLANE_P(1770, 2360), PLANE2_P(1200, 1150);
static const V CRATER_P(2800, 2200), CRATER_CAVE_P(2650, 2360), MOUNTAIN_P(3100, 920), BASE_DOOR_P(3100, 1070);
static const V CAVE4_P(1940, 2250);
static V SHORE_CONT(0, 2130);  // грузовые контейнеры на западном берегу: левый верхний угол площадки 150x240 (ищется в initIsland)
static V YACHT_C(4650, 2000);  // центр яхты в море (ищется в initIsland)
static const int CRATER_R = 175;  // воронка: радиус (сверху непроходима)
static const V FLARE_P(2760, 1010);  // сигнальный пистолет: в горах зимнего биома
static const V CAVES_P[3] = {V(2450, 2650), V(1700, 950), V(3150, 3150)};
struct Lake {
    V c;
    int r;
};
static const Lake LAKES[6] = {{V(1400, 2100), 150}, {V(2800, 1750), 180}, {V(2000, 1700), 120},
                              {V(1100, 2800), 130}, {V(3200, 2500), 110}, {V(2500, 1150), 140}};
static const V VILLAGES[4] = {V(1200, 2450), V(2700, 3000), V(2300, 2000), V(2000, 1100)};

// реки: ломаные линии (координаты острова сдвинуты на 500)
static const int RIVER_W = 56;
static vector<vector<V>> RIVERS;
// ---------- форма острова: неровный берег с заливами и мысами ----------
static const V ISLE_C(2000, 2000);                     // центр острова
static const float MAP_MIN = -1400, MAP_MAX = 5400;    // рамка, в которую вписан остров
static float angDiff(float a, float b) { return fmodf(a - b + 9.42477796f, 6.28318531f) - 3.14159265f; }
// радиус берега в направлении th (радианы); остров «звёздчатый» вокруг центра, все старые места лежат далеко от берега
static float coastR(float th) {
    float r = 2750;
    r += 170 * sinf(2 * th + 0.7f) + 130 * sinf(3 * th + 2.1f) + 100 * sinf(5 * th + 0.3f) + 70 * sinf(7 * th + 4.0f) +
         42 * sinf(11 * th + 1.1f) + 26 * sinf(17 * th + 2.7f);
    static const float bump[9][3] = {{1.75f, -430, 0.13f}, {4.3f, -400, 0.11f}, {5.55f, 380, 0.10f}, {0.55f, 330, 0.11f}, {3.05f, 360, 0.10f},
                                     {2.45f, -330, 0.09f}, {5.0f, -380, 0.08f}, {0.05f, -260, 0.07f}, {3.7f, 250, 0.08f}};
    for (auto& b : bump) {  // заливы (минус) и мысы (плюс)
        float d = angDiff(th, b[0]) / b[2];
        r += b[1] * expf(-d * d);
    }
    return r;
}
// сколько единиц от берега вглубь острова (меньше 0 — уже в воде)
static float coastE(V q) {
    float dx = q.x - ISLE_C.x, dy = q.y - ISLE_C.y;
    return coastR(atan2f(dy, dx)) - sqrtf(dx * dx + dy * dy);
}
// маленькие декоративные островки вокруг основного острова
struct Islet {
    V c;
    float r, ph;
};
static const int N_ISLETS = 9;
static Islet ISLETS[N_ISLETS];
static float isletR(const Islet& s, float th) { return s.r * (1 + 0.20f * sinf(3 * th + s.ph) + 0.11f * sinf(5 * th + s.ph * 1.7f)); }
static float isletE(const Islet& s, V q) {
    V d = q - s.c;
    return isletR(s, atan2f(d.y, d.x)) - vlen(d);
}
static int isletAt(V q) {
    for (int i = 0; i < N_ISLETS; i++)
        if (vdist(q, ISLETS[i].c) < ISLETS[i].r * 1.4f && isletE(ISLETS[i], q) >= 0) return i;
    return -1;
}
static void initRivers() {
    auto mkr = [](initializer_list<V> pts) {
        vector<V> v;
        for (V p : pts) v.push_back(V(p.x + 500, p.y + 500));
        RIVERS.push_back(v);
    };
    mkr({V(2300, 1250), V(2700, 1180), V(3100, 1250), V(3500, 1180), V(3900, 1250)});
    mkr({V(900, 1600), V(600, 1500), V(300, 1550), V(-600, 1500)});
    mkr({V(2000, 650), V(1750, 400), V(1800, 0), V(1750, -600)});
    mkr({V(600, 2300), V(700, 2700), V(650, 3050), V(700, 3600)});
    mkr({V(1500, 1200), V(1200, 1400), V(900, 1600)});
    // каждая река берёт начало в своём озере и течёт в одну сторону до океана: продолжается только устье
    // (последняя река впадает в озеро, поэтому её не продолжаем), начало не трогаем — реки не пересекают остров насквозь
    for (size_t i = 0; i + 1 < RIVERS.size(); i++) {
        vector<V>& r = RIVERS[i];
        V a = r.back(), dir = vnorm(a - r[r.size() - 2]), p = a;
        for (int n = 0; n < 300 && coastE(p) > -120; n++) p = p + dir * 50;
        r.push_back(p);
    }
}
static float distSeg(V p, V a, V b) {
    V ab = b - a;
    float l2 = ab.x * ab.x + ab.y * ab.y;
    float t = l2 > 0 ? clampf(((p.x - a.x) * ab.x + (p.y - a.y) * ab.y) / l2, 0, 1) : 0;
    return vdist(p, a + ab * t);
}
static bool inRiver(V q, float pad = 0) {
    for (auto& r : RIVERS)
        for (size_t i = 0; i + 1 < r.size(); i++)
            if (distSeg(q, r[i], r[i + 1]) < RIVER_W / 2 + pad) return true;
    return false;
}
// яхта справа (на воде, но можно ходить по палубе); грузовые контейнеры стоят на западном берегу
static Rc DECKS[1] = {{4500, 1940, 300, 120}};  // палуба яхты (пересчитывается в initIsland)
static bool onDeck(V q) {
    for (auto& d : DECKS)
        if (inRc(q.x, q.y, d)) return true;
    return false;
}
struct Mount {
    V c;
    float k;
};
static const Mount MOUNTAINS[3] = {{V(3100, 920), 1.0f}, {V(2620, 860), 0.7f}, {V(2830, 1150), 0.5f}};
static const V CONSOLE_P(800, 730), RADAR_P(1330, 860), ALTAR_P(1840, 900), COT_P(1840, 1100);  // CONSOLE_P — пьедестал с артефактом на Базе в горе
static const Rc MEDBAY = {80, 660, 420, 300};

// размеры измерений (режимы 0..7)
static const int SIZE_W[9] = {1800, 1800, 1800, 2400, 1400, 2000, 1600, 1800, 1200};
static const int SIZE_H[9] = {2700, 3300, 2700, 4600, 1000, 1500, 1100, 4300, 1850};

struct Door {
    Rc r;
    const char* name;
    bool gold;  // false = обычная ключ-карта, true = золотая
};
enum { Z_FLOOR = 0, Z_CLIFF, Z_WATER, Z_GATE, Z_DOOR, Z_ROCK };  // зоны пещер
// фигура пещеры: круг (a — радиус), прямоугольник (a, b — ширина и высота) или эллипс (a, b — полуоси)
struct Carve {
    int z, type;
    float x, y, a, b;
};
static const int CS = 16;  // размер клетки сетки проходимости
struct Geo {
    bool has = false;
    vector<Rc> floor, cliff, water, gate;  // старый способ (лаборатория): прямоугольники
    vector<Door> doors;
    vector<Carve> ops;                     // новый способ: пещера собирается из фигур по порядку, поздние перекрывают ранние
    int gw = 0, gh = 0;
    vector<unsigned char> grid;            // сетка проходимости
};
static Geo GEO[9];
static vector<V> NOOKS[9];  // закоулки пещер (сюда прячут лак для волос)

struct Portal {
    V pos;
    int to;
    bool hasSp;
    V sp;
    const char* key;
};
static vector<Portal> PORTALS[9];
static V ENTRY_SPAWN[9];

struct EntPt {
    V p;
    int mode;
};
static bool hasNotes(int m) { return m < 0 || GEO[m].has || m == 4; }  // на поверхности тоже есть записка (пасхалка)  // в пещерах и на дне воронки есть записки
static const EntPt ENT[5] = {{V(2450, 2650), 0}, {V(1700, 950), 1}, {V(3150, 3150), 2}, {V(2650, 2360), 3}, {V(1940, 2250), 8}};

struct P3 {
    float x, y, r;
};
static void gDisk(int m, int z, float x, float y, float r) { GEO[m].ops.push_back({z, 0, x, y, r, 0}); }
static void gRect(int m, int z, float x, float y, float w, float h) { GEO[m].ops.push_back({z, 1, x, y, w, h}); }
static void gEll(int m, int z, float x, float y, float rx, float ry) { GEO[m].ops.push_back({z, 2, x, y, rx, ry}); }
// извилистый тоннель по точкам (x, y, радиус): сглаженная кривая, ширина плавно меняется
static void gPath(int m, int z, initializer_list<P3> il) {
    vector<P3> pts(il);
    for (size_t i = 0; i + 1 < pts.size(); i++) {
        P3 p0 = pts[i ? i - 1 : 0], p1 = pts[i], p2 = pts[i + 1], p3 = pts[i + 2 < pts.size() ? i + 2 : i + 1];
        float len = hypotf(p2.x - p1.x, p2.y - p1.y);
        int n = max(2, (int)(len / (min(p1.r, p2.r) * 0.35f)));
        for (int k = 0; k <= n; k++) {
            float t = (float)k / n, t2 = t * t, t3 = t2 * t;
            float x = 0.5f * (2 * p1.x + (-p0.x + p2.x) * t + (2 * p0.x - 5 * p1.x + 4 * p2.x - p3.x) * t2 + (-p0.x + 3 * p1.x - 3 * p2.x + p3.x) * t3);
            float y = 0.5f * (2 * p1.y + (-p0.y + p2.y) * t + (2 * p0.y - 5 * p1.y + 4 * p2.y - p3.y) * t2 + (-p0.y + 3 * p1.y - 3 * p2.y + p3.y) * t3);
            gDisk(m, z, x, y, p1.r + (p2.r - p1.r) * t);
        }
    }
}
// зал: эллипс с неровными выступами по краю
static void gBlob(int m, int z, float cx, float cy, float rx, float ry, int seed) {
    gEll(m, z, cx, cy, rx, ry);
    int n = 6 + seed % 3;
    for (int i = 0; i < n; i++) {
        float a = (i + 0.35f * ((seed * 7 + i * 13) % 10) / 10.0f) * 6.2831853f / n + (float)seed;
        float k = 0.86f + 0.1f * (((seed * 31 + i * 17) % 7) / 6.0f);
        float r = min(rx, ry) * (0.22f + 0.1f * (((seed * 11 + i * 5) % 5) / 4.0f));
        gDisk(m, z, cx + cosf(a) * rx * k, cy + sinf(a) * ry * k, r);
    }
}
// растр: клетки пещеры по фигурам (старые прямоугольные пещеры переводятся в фигуры автоматически)
static void buildGrid(int m) {
    Geo& go = GEO[m];
    if (!go.has) return;
    go.gw = SIZE_W[m] / CS + 2;
    go.gh = SIZE_H[m] / CS + 2;
    go.grid.assign((size_t)go.gw * go.gh, Z_ROCK);
    if (go.ops.empty()) {
        auto addR = [&](int z, const Rc& r) { go.ops.push_back({z, 1, (float)r.x, (float)r.y, (float)r.w, (float)r.h}); };
        for (auto& r : go.gate) addR(Z_GATE, r);
        for (auto& r : go.water) addR(Z_WATER, r);
        for (auto& r : go.cliff) addR(Z_CLIFF, r);
        for (auto& r : go.floor) addR(Z_FLOOR, r);
    }
    for (auto& d : go.doors) go.ops.push_back({Z_DOOR, 1, (float)d.r.x, (float)d.r.y, (float)d.r.w, (float)d.r.h});
    for (auto& c : go.ops) {
        float x0, y0, x1, y1;
        if (c.type == 0) { x0 = c.x - c.a; x1 = c.x + c.a; y0 = c.y - c.a; y1 = c.y + c.a; }
        else if (c.type == 1) { x0 = c.x; x1 = c.x + c.a; y0 = c.y; y1 = c.y + c.b; }
        else { x0 = c.x - c.a; x1 = c.x + c.a; y0 = c.y - c.b; y1 = c.y + c.b; }
        int cx0 = max(0, (int)floorf(x0 / CS)), cx1 = min(go.gw - 1, (int)floorf(x1 / CS));
        int cy0 = max(0, (int)floorf(y0 / CS)), cy1 = min(go.gh - 1, (int)floorf(y1 / CS));
        for (int cy = cy0; cy <= cy1; cy++)
            for (int cx = cx0; cx <= cx1; cx++) {
                float qx = (cx + 0.5f) * CS, qy = (cy + 0.5f) * CS;
                bool in;
                if (c.type == 0) in = (qx - c.x) * (qx - c.x) + (qy - c.y) * (qy - c.y) <= c.a * c.a;
                else if (c.type == 1) in = qx >= c.x && qx < c.x + c.a && qy >= c.y && qy < c.y + c.b;
                else in = (qx - c.x) * (qx - c.x) / (c.a * c.a) + (qy - c.y) * (qy - c.y) / (c.b * c.b) <= 1;
                if (in) go.grid[(size_t)cy * go.gw + cx] = (unsigned char)c.z;
            }
    }
}
static int zoneIn(int m, V q) {
    const Geo& go = GEO[m];
    if (go.gw == 0) return Z_ROCK;
    int cx = (int)floorf(q.x / CS), cy = (int)floorf(q.y / CS);
    if (cx < 0 || cy < 0 || cx >= go.gw || cy >= go.gh) return Z_ROCK;
    return go.grid[(size_t)cy * go.gw + cx];
}
// пол вокруг точки радиуса r целиком открыт
static bool openFloor(int m, V q, float r) {
    if (zoneIn(m, q) != Z_FLOOR) return false;
    for (int i = 0; i < 8; i++) {
        float a = i * 0.785398f;
        if (zoneIn(m, q + V(cosf(a), sinf(a)) * r) != Z_FLOOR) return false;
    }
    return true;
}
// ближайшая точка пола к q (не ближе need от стен)
static V snapFloor(int m, V q, float need = 0) {
    if (need <= 0 ? zoneIn(m, q) == Z_FLOOR : openFloor(m, q, need)) return q;
    for (float rad = CS; rad < 700; rad += CS)
        for (int i = 0; i < 24; i++) {
            float a = i * 0.261799f;
            V c = q + V(cosf(a), sinf(a)) * rad;
            if (need <= 0 ? zoneIn(m, c) == Z_FLOOR : openFloor(m, c, need)) return c;
        }
    return q;
}
// случайная открытая точка пола около c
static V floorNear(int m, V c, float rad, float need = 40) {
    for (int i = 0; i < 60; i++) {
        float a = rndf(0, 6.2831853f), d = rndf(0, rad);
        V q = c + V(cosf(a), sinf(a)) * d;
        if (openFloor(m, q, need)) return q;
    }
    return snapFloor(m, c, need);
}

static void initGeo() {
    {  // пещера 1: извилистые ходы, обрыв-стена, две дальние комнаты и закоулки
        int m = 0;
        GEO[m].has = true;
        gPath(m, Z_FLOOR, {{900, 2000, 95}, {850, 1900, 78}, {770, 1780, 70}, {790, 1650, 64}, {880, 1560, 60}, {935, 1500, 58}, {935, 1280, 58}, {990, 1180, 66}, {960, 1100, 80}});
        gBlob(m, Z_FLOOR, 900, 2250, 470, 300, 1);
        gBlob(m, Z_FLOOR, 940, 1030, 560, 190, 2);
        gPath(m, Z_FLOOR, {{420, 1030, 80}, {330, 930, 68}, {260, 820, 64}, {320, 700, 68}, {270, 580, 66}, {340, 470, 72}});
        gBlob(m, Z_FLOOR, 430, 300, 340, 220, 3);
        gPath(m, Z_FLOOR, {{1460, 1030, 80}, {1540, 930, 66}, {1470, 820, 62}, {1550, 700, 66}, {1480, 580, 64}, {1440, 470, 70}});
        gBlob(m, Z_FLOOR, 1390, 300, 340, 220, 4);
        gPath(m, Z_FLOOR, {{770, 1780, 60}, {650, 1760, 50}, {560, 1790, 52}});
        gBlob(m, Z_FLOOR, 520, 1790, 90, 70, 5);
        gPath(m, Z_FLOOR, {{260, 820, 60}, {150, 800, 48}, {120, 740, 48}});
        gBlob(m, Z_FLOOR, 110, 700, 70, 60, 6);
        gPath(m, Z_FLOOR, {{1550, 700, 60}, {1650, 670, 48}, {1690, 610, 48}});
        gBlob(m, Z_FLOOR, 1690, 580, 70, 60, 7);
        gRect(m, Z_CLIFF, 870, 1320, 130, 180);  // скальная стена: лезть с альпинистским топором
        NOOKS[m] = {V(520, 1790), V(110, 700), V(1690, 580)};
    }
    {  // пещера 2: ворота и рычаг, длинный извилистый путь к луку
        int m = 1;
        GEO[m].has = true;
        gPath(m, Z_FLOOR, {{900, 2580, 95}, {820, 2460, 76}, {750, 2340, 68}, {800, 2210, 64}, {900, 2110, 60}, {960, 2000, 64}, {900, 1900, 72}});
        gBlob(m, Z_FLOOR, 900, 2850, 470, 290, 11);
        gBlob(m, Z_FLOOR, 900, 1720, 560, 200, 12);
        gPath(m, Z_FLOOR, {{400, 1720, 80}, {290, 1600, 66}, {250, 1460, 62}, {330, 1340, 64}, {300, 1220, 66}, {370, 1110, 72}});
        gBlob(m, Z_FLOOR, 440, 960, 330, 190, 13);
        gPath(m, Z_FLOOR, {{1400, 1720, 80}, {1510, 1620, 66}, {1470, 1490, 62}, {1540, 1370, 60}, {1490, 1250, 64}});
        gBlob(m, Z_FLOOR, 1450, 1130, 280, 170, 14);
        gPath(m, Z_FLOOR, {{1450, 1000, 60}, {1450, 860, 60}, {1450, 850, 60}, {1400, 760, 64}, {1290, 690, 68}, {1190, 610, 64}, {1130, 510, 66}, {1200, 410, 70}, {1120, 320, 66}});
        gBlob(m, Z_FLOOR, 1000, 200, 420, 150, 15);
        gPath(m, Z_FLOOR, {{750, 2340, 60}, {640, 2330, 50}, {550, 2370, 52}});
        gBlob(m, Z_FLOOR, 520, 2380, 90, 70, 16);
        gPath(m, Z_FLOOR, {{250, 1460, 60}, {140, 1440, 48}, {110, 1380, 48}});
        gBlob(m, Z_FLOOR, 100, 1340, 60, 60, 17);
        gPath(m, Z_FLOOR, {{1540, 1370, 60}, {1650, 1340, 48}, {1690, 1280, 48}});
        gBlob(m, Z_FLOOR, 1690, 1250, 70, 60, 18);
        gRect(m, Z_GATE, 1385, 890, 130, 40);  // ворота в проходе
        NOOKS[m] = {V(520, 2380), V(100, 1340), V(1690, 1250)};
    }
    {  // пещера 3: подводные пути и акваланг
        int m = 2;
        GEO[m].has = true;
        gPath(m, Z_WATER, {{640, 2010, 76}, {560, 1890, 70}, {490, 1770, 66}, {540, 1640, 62}, {450, 1520, 64}, {470, 1390, 66}, {420, 1230, 70}});
        gPath(m, Z_WATER, {{1160, 2010, 76}, {1240, 1890, 70}, {1310, 1770, 66}, {1260, 1640, 62}, {1350, 1520, 64}, {1330, 1390, 66}, {1380, 1230, 70}});
        gPath(m, Z_WATER, {{540, 1640, 56}, {660, 1590, 50}, {760, 1560, 50}});  // подводный ход к воздушному карману
        gBlob(m, Z_FLOOR, 900, 2250, 470, 300, 21);
        gBlob(m, Z_FLOOR, 450, 1030, 340, 240, 22);
        gBlob(m, Z_FLOOR, 1350, 1030, 340, 240, 23);
        gBlob(m, Z_FLOOR, 800, 1540, 90, 70, 24);
        gPath(m, Z_FLOOR, {{600, 900, 70}, {720, 820, 64}, {860, 760, 60}, {1000, 820, 64}, {1140, 880, 70}});
        gPath(m, Z_FLOOR, {{860, 760, 60}, {860, 640, 52}, {900, 560, 50}});
        gBlob(m, Z_FLOOR, 900, 520, 100, 80, 25);
        NOOKS[m] = {V(800, 1540), V(900, 520)};
    }
    {  // тропа к воронке: длинный извилистый путь с просторными залами
        int m = 3;
        GEO[m].has = true;
        gBlob(m, Z_FLOOR, 1000, 4300, 330, 190, 31);
        gPath(m, Z_FLOOR, {{1000, 4110, 80}, {900, 3990, 70}, {780, 3870, 64}, {740, 3730, 60}, {820, 3600, 62}, {960, 3520, 66}, {1100, 3480, 72}});
        gBlob(m, Z_FLOOR, 1250, 3250, 430, 270, 32);
        gPath(m, Z_FLOOR, {{1320, 3050, 60}, {1320, 2730, 60}, {1400, 2630, 66}, {1530, 2540, 64}, {1600, 2410, 62}, {1520, 2280, 64}, {1390, 2200, 68}, {1250, 2150, 74}});
        gBlob(m, Z_FLOOR, 1050, 2040, 420, 200, 33);
        gPath(m, Z_FLOOR, {{1530, 2540, 56}, {1650, 2550, 48}, {1720, 2490, 48}});
        gBlob(m, Z_FLOOR, 1740, 2470, 80, 70, 34);
        gPath(m, Z_FLOOR, {{850, 1910, 70}, {720, 1800, 64}, {650, 1670, 60}, {720, 1540, 64}, {830, 1450, 68}, {930, 1380, 72}});
        gBlob(m, Z_FLOOR, 1100, 1130, 640, 470, 35);
        gPath(m, Z_FLOOR, {{1100, 700, 64}, {1100, 520, 60}});
        gBlob(m, Z_FLOOR, 1100, 330, 330, 160, 36);
        NOOKS[m] = {V(1740, 2470)};
    }
    {  // подземный ход к горе: обрыв, подводный путь, ворота и тайная дверь
        int m = 7;
        GEO[m].has = true;
        gBlob(m, Z_FLOOR, 900, 3850, 380, 230, 41);
        gPath(m, Z_FLOOR, {{900, 3620, 80}, {820, 3500, 70}, {760, 3380, 64}, {830, 3260, 60}, {920, 3160, 58}, {930, 3100, 58}, {930, 2850, 58}, {880, 2760, 64}, {800, 2660, 72}});
        gRect(m, Z_CLIFF, 865, 2910, 130, 190);
        gBlob(m, Z_FLOOR, 800, 2500, 440, 190, 42);
        gPath(m, Z_FLOOR, {{520, 2500, 60}, {400, 2540, 50}, {330, 2490, 50}});
        gBlob(m, Z_FLOOR, 300, 2490, 80, 70, 43);
        gPath(m, Z_WATER, {{800, 2330, 66}, {720, 2200, 62}, {780, 2080, 60}, {700, 1970, 62}, {760, 1870, 64}});
        gBlob(m, Z_FLOOR, 800, 1660, 480, 210, 44);
        gPath(m, Z_FLOOR, {{800, 1500, 60}, {800, 1370, 60}, {800, 1340, 60}, {860, 1260, 64}, {960, 1170, 66}, {1020, 1070, 62}, {960, 970, 66}});
        gRect(m, Z_GATE, 735, 1350, 130, 40);
        gBlob(m, Z_FLOOR, 1000, 850, 340, 200, 45);
        gPath(m, Z_FLOOR, {{1000, 700, 60}, {1000, 540, 60}, {950, 460, 64}, {880, 370, 66}, {880, 330, 60}, {880, 230, 60}});
        gBlob(m, Z_FLOOR, 880, 130, 300, 90, 46);
        GEO[m].doors = {{{815, 300, 130, 40}, "gold2", true}};
        NOOKS[m] = {V(300, 2490)};
    }
    {  // маленькая пещера у самолёта: два извилистых тоннеля сходятся в зал с рогаткой и фонариком
        int m = 8;
        GEO[m].has = true;
        gBlob(m, Z_FLOOR, 600, 1550, 330, 190, 51);
        gPath(m, Z_FLOOR, {{450, 1400, 50}, {380, 1290, 52}, {300, 1180, 48}, {330, 1060, 52}, {420, 950, 50}, {430, 840, 56}});
        gPath(m, Z_FLOOR, {{750, 1400, 50}, {820, 1290, 52}, {890, 1180, 50}, {850, 1060, 52}, {770, 950, 50}, {760, 840, 56}});
        gBlob(m, Z_FLOOR, 600, 740, 330, 130, 52);
        gPath(m, Z_FLOOR, {{600, 640, 60}, {560, 550, 66}, {620, 470, 70}});
        gBlob(m, Z_FLOOR, 600, 330, 400, 240, 53);
        gPath(m, Z_FLOOR, {{300, 1180, 44}, {190, 1160, 44}, {130, 1100, 44}});
        gBlob(m, Z_FLOOR, 110, 1080, 70, 60, 54);
        gPath(m, Z_FLOOR, {{890, 1180, 44}, {1010, 1160, 44}, {1070, 1100, 44}});
        gBlob(m, Z_FLOOR, 1090, 1080, 70, 60, 55);
        NOOKS[m] = {V(110, 1080), V(1090, 1080)};
    }
    GEO[5].has = true;
    GEO[5].floor = {{500, 700, 1100, 700}, {350, 1000, 150, 120}, {180, 980, 130, 160}, {1600, 1000, 100, 100},
                    {1700, 780, 280, 560}, {900, 600, 200, 100}, {400, 60, 1200, 500}};
    GEO[5].doors = {{{900, 560, 200, 40}, "boss", false}, {{310, 1000, 40, 120}, "gold1", true}};

    PORTALS[8] = {{V(600, 1720), -1, false, V(), "exit"}};
    ENTRY_SPAWN[8] = V(600, 1640);
    PORTALS[0] = {{V(900, 2530), -1, false, V(), "exit"}};
    PORTALS[1] = {{V(900, 3110), -1, false, V(), "exit"}};
    PORTALS[2] = {{V(900, 2530), -1, false, V(), "exit"}};
    PORTALS[3] = {{V(1000, 4450), -1, false, V(), "exit"}, {V(1100, 300), 4, true, V(700, 800), "fwd"}};
    PORTALS[4] = {{V(700, 970), -1, false, V(), "climb"}, {V(700, 85), 5, true, V(800, 1300), "lab"}};
    PORTALS[5] = {{V(800, 1370), 4, true, V(700, 190), "back"}, {V(210, 1060), 7, true, V(900, 3930), "fwd"}};
    PORTALS[6] = {{V(800, 985), 7, true, V(880, 215), "back"}};
    PORTALS[7] = {{V(900, 4020), 5, true, V(290, 1060), "back"}, {V(880, 110), 6, true, V(800, 890), "fwd"}};

    ENTRY_SPAWN[0] = V(900, 2420);
    ENTRY_SPAWN[1] = V(900, 3000);
    ENTRY_SPAWN[2] = V(900, 2420);
    ENTRY_SPAWN[3] = V(1000, 4370);
    ENTRY_SPAWN[6] = V(800, 890);
    for (int m = 0; m < 9; m++) buildGrid(m);
}

static Pr plabel(const string& k) {
    if (k == "exit") return {"ВЫХОД", "EXIT"};
    if (k == "fwd") return {"ВПЕРЁД", "FORWARD"};
    if (k == "climb") return {"ВЫЛЕЗТИ", "CLIMB OUT"};
    if (k == "lab") return {"ЛАБОРАТОРИЯ", "LAB"};
    return {"НАЗАД", "BACK"};
}
static const Pr DIM_MSG = {"Ты попал в другое измерение...", "You entered another dimension..."};
static Pr entMsg(int m) {
    if (m == 3) return {"Длинная тёмная тропа ведёт к воронке...", "A long dark path leads to the crater..."};
    if (m == 8) return {"Маленькая пещера у самолёта. Здесь много тоннелей.", "A small cave by the plane. It has tunnels."};
    return DIM_MSG;
}
static Pr portalMsg(int m) {
    switch (m) {
        case 4: return {"Дно воронки. Впереди светится металлическая дверь.", "The bottom of the crater. A metal door glows ahead."};
        case 5: return {"Лаборатория. Всюду тела, кровь и следы взрывов. Ищи ключ-карту.", "The laboratory. Bodies, blood and blast marks everywhere. Find a keycard."};
        case 6: return {"Пункт управления в горе. Здесь решается судьба острова.", "The control room in the mountain. The island's fate is decided here."};
        default: return {"Подземный ход к горе. Придётся лезть, нырять и открывать ворота.", "The passage to the mountain. You will have to climb, dive and open a gate."};
    }
}
static bool hasPortalMsg(int m) { return m >= 4 && m <= 7; }
static Col FLOORC[9] = {C(75, 62, 90), C(75, 62, 90), C(75, 62, 90), C(82, 70, 68),
                        C(95, 70, 45), C(205, 210, 222), C(50, 60, 75), C(80, 84, 98), C(78, 66, 84)};
static Pr placeName(int m) {
    static const Pr P[9] = {{"Пещера 1", "Cave 1"}, {"Пещера 2", "Cave 2"}, {"Пещера 3", "Cave 3"},
                            {"Тропа к воронке", "Crater Path"}, {"Дно воронки", "Crater Bottom"},
                            {"Лаборатория", "Laboratory"}, {"Пункт управления", "Control Room"},
                            {"Подземный ход", "Underground Passage"}, {"Пещера у самолёта", "Plane Cave"}};
    return P[m];
}
static bool isDarkMode(int m) { return m == 0 || m == 1 || m == 2 || m == 3 || m == 7 || m == 8; }

// ---------- оружие ----------
enum { W_FISTS = 0, W_OLDAXE, W_AXE, W_BOW, W_PISTOL, W_SLING, W_KATANA, W_FLARE, W_CHAINSAW, W_MACHETE, W_XBOW, W_SPRAY, W_SPEAR };
static const float STAM_MAX = 120;  // максимальная выносливость
struct Weapon {
    Pr name;
    float dmg, rng, cd;
    bool ranged;
    float speed;
    int ammo;  // 0 нет, 1 стрелы, 2 патроны, 3 жёлуди, 4 сигнальные патроны
};
static const Weapon WEAPONS[13] = {
    {{"Кулаки", "Fists"}, 6, 45, 0.5f, false, 0, 0},
    {{"Обычный топор", "Axe"}, 26, 62, 0.6f, false, 0, 0},
    {{"Современный топор", "Modern Axe"}, 42, 78, 0.5f, false, 0, 0},
    {{"Современный лук", "Modern Bow"}, 30, 0, 0.9f, true, 760, 1},
    {{"Пистолет", "Pistol"}, 22, 0, 0.35f, true, 750, 2},
    {{"Рогатка", "Slingshot"}, 18, 0, 0.5f, true, 480, 3},
    {{"Катана", "Katana"}, 26, 70, 0.22f, false, 0, 0},
    {{"Сигнальный пистолет", "Flare gun"}, 27, 0, 0.6f, true, 750, 4},
    {{"Бензопила", "Chainsaw"}, 10, 56, 0.1f, false, 0, 0},
    {{"Мачете", "Machete"}, 55, 52, 0.6f, false, 0, 0},
    {{"Арбалет", "Crossbow"}, 26, 0, 0.45f, true, 700, 1},
    {{"Лак для волос", "Hair spray"}, 8, 0, 0.1f, true, 0, 0},  // огнемёт: dmg — урон в секунду, см. sprayTick
    {{"Копьё", "Spear"}, 20, 105, 0.42f, false, 0, 0},         // большая дальность, удары быстрее среднего
};
enum { K_NATIVE = 0, K_MUTANT, K_MINI, K_BOSS, K_RABBIT, K_DEER, K_FISH, K_TURTLE, K_RACCOON, K_BIRD, K_LIZARD, K_LARVA };
static int foodHp(int k) {
    switch (k) {
        case K_RABBIT: return 8;
        case K_DEER: return 20;
        case K_TURTLE: return 8;
        case K_RACCOON: return 12;
        case K_BIRD: return 4;
        case K_LIZARD: return 10;
        default: return 5;
    }
}
static int foodHunger(int k) {
    switch (k) {
        case K_RABBIT: return 18;
        case K_DEER: return 40;
        case K_TURTLE: return 22;
        case K_RACCOON: return 30;
        case K_BIRD: return 10;
        case K_LIZARD: return 26;
        default: return 12;
    }
}
static float animalHp(int k) {
    switch (k) {
        case K_RABBIT: return 10;
        case K_DEER: return 30;
        case K_TURTLE: return 20;
        case K_RACCOON: return 18;
        case K_BIRD: return 6;
        case K_LIZARD: return 28;
        default: return 5;
    }
}
static Pr animalName(int k) {
    switch (k) {
        case K_RABBIT: return {"заяц", "rabbit"};
        case K_DEER: return {"олень", "deer"};
        case K_TURTLE: return {"черепаха", "turtle"};
        case K_RACCOON: return {"енот", "raccoon"};
        case K_BIRD: return {"птичка", "bird"};
        case K_LIZARD: return {"варан", "monitor lizard"};
        default: return {"рыба", "fish"};
    }
}


// ---------- сущности ----------
struct Ent {
    V p;
    float hp = 0, mx = 0;
    int kind = K_NATIVE;
    bool hasHome = false;
    V home;
    float burn = 0;
    int stuck = 0;
    float wt = 0;
    V wd;
    // босс
    float ch = 0, cd = 0;
    V dir;
    bool m1 = false, m2 = false;
    float slam = 0, stun = 0, flash = 0;
    int nxt = 0;
    // животные
    int lake = -1;
    float t = 0;
    bool night = false;  // ночной абориген: сильнее и живучее
    float sm = 1;        // во сколько раз уже усилены HP (день и сложность)
    bool stay = false;   // ночной враг, который остаётся на острове и днём
    bool fly = false;    // птица: летит (иначе сидит)
    int var = 0;         // рыбка: номер цвета
    // атаки врагов: замах -> удар, у мини-боссов ещё таран и личинки, у главного босса ударная волна
    float atk = 0, atk_w = 0.4f;   // замах: сколько осталось / сколько длится
    float swing = 0;               // удар: сколько осталось секунд анимации
    float atk_cd = 0;              // пауза после удара
    V atk_dir;                     // куда направлен удар или рывок
    bool atk_hit = false;          // рывок уже задел игрока
    float dash = 0, dash_cd = 0, tele = 0;  // таран: идёт / перезарядка / подготовка (прицеливание)
    float spawn_t = 0, spawn_cd = 0;        // выпуск личинок: подготовка / перезарядка
    float wave = -1, waveR = 0;    // ударная волна босса: возраст (-1 — нет) и радиус
    V waveP;                       // центр ударной волны
};
struct Proj {
    V p, v;
    float dmg = 0, life = 0;
    bool arrow = false, molo = false, acorn = false, flare = false, expl = false;
};
struct EProj {
    V p, v;
    float life = 0, dmg = 0;
};
struct Flame {
    V p;
    float t = 0;
    Flame() {}
    Flame(V p_, float t_) : p(p_), t(t_) {}
};
enum { D_ARROWS = 0, D_ARMOR = 1, D_SHELL = 2, D_STEALTH = 3 };
struct Drop {
    V p;
    int kind = 0, n = 0, mode = -1;
    Drop() {}
    Drop(V p_, int k_, int n_, int m_) : p(p_), kind(k_), n(n_), mode(m_) {}
};
struct Hut {
    V p;
    bool looted = false;
    int molo = 0, expl = 0;
    bool saw = false;  // в этой хижине лежит бензопила (хардкор)
    bool xbow = false;  // в этой хижине лежит арбалет (только Хардкор)
    bool coastal = false;  // береговая хижина на сваях
    bool spear = false;    // в этой береговой хижине лежит копьё
};
enum { WP_KATANA = 0, WP_FLARE };
struct WPick {  // оружие, лежащее в мире
    V p;
    int kind = 0;
    bool got = false;
};
struct Blast {
    V p;
    float t = 0;
};
struct Bush {
    V p;
    bool ok = true;
    float t = 0;
};
struct Deco {
    V p;
    int r = 0, a = 0;
};
struct Acorn {
    V p;
    bool ok = true;
    float t = 0;
};
struct Wave {
    V p;
    float age = 0, life = 3;
};
enum { CK_WEAPON = 0, CK_MED, CK_MOLO, CK_AMMO, CK_ARROWS, CK_BULLETS, CK_ACORNS, CK_EXPL, CK_SNACK, CK_FLARES };
struct Chest {
    V p;
    int kind = 0, w = 0, n = 0, m = 0;
    bool got = false;
};
enum { IT_CLIMB = 0, IT_SCUBA = 1, IT_FLASH = 2 };
struct Item {
    V p;
    int kind = 0;
    bool got = false;
    Item() {}
    Item(V p_, int k_, bool g_) : p(p_), kind(k_), got(g_) {}
};
enum { NT_CLIMB = 0, NT_SCUBA = 1, NT_LEVER = 2, NT_LORE = 3, NT_DRAW_LAKE = 4, NT_DRAW_MOUNT = 5, NT_DRAW_HUT = 6, NT_DRAW_PLANE = 7, NT_DRAW_ALTAR = 8, NT_CAT = 9 };
struct Note {
    V p;
    int kind = 0;
    Note() {}
    Note(V p_, int k_) : p(p_), kind(k_) {}
};
struct Corpse {
    V p;
    int ang = 0, kind = 0, trail = -1;
};
struct Decor {
    vector<Corpse> corpses;
    vector<array<int, 3>> blood, scorch, glass, pebbles;
    V cardP;
    bool cardGot = false;
};
struct Girl {
    bool exists = false;
    V p;
    int state = 0;  // 0 лежит, 1 несёшь, 2 у алтаря
};
struct Cave {
    vector<Ent> en;
    vector<Chest> chests;
    vector<Item> items;
    vector<Note> notes;
    vector<V> stones;
    bool hasLever = false;
    V lever;
    int slots = 0;
    bool gate = false;
    vector<V> torches;
    bool doorBoss = false, doorGold1 = false, doorGold2 = false;
    Decor decor;
    Girl girl;
    vector<Deco> deco;  // жуткий декор: a — вид (0 череп, 1 тело, 2 камни), r — угол
};
static bool& doorFlag(Cave& c, const char* name) {
    if (!strcmp(name, "boss")) return c.doorBoss;
    if (!strcmp(name, "gold1")) return c.doorGold1;
    return c.doorGold2;
}

// мешок с вещами на месте гибели (сложная сложность)
struct DeathBag {
    int mode = -1;
    V p;
    vector<int> owned;
    float armor = 0;
    int wood = 0, molo = 0, arrows = 0, bullets = 0, rocks = 0, acorns = 0;
    int flares = 0, expl = 0;
    int bars = 0, sodas = 0;
    float stealth = 0, spray = 0;
    bool flashlight = false;
    bool climb = false, scuba = false, card = false, gold = false;
};

struct Fx {  // короткие эффекты: дымок, гильза, искры
    V p, v;
    float t = 0, life = 0.5f, rot = 0, size = 5;
    int kind = 0, var = 0;  // kind: 0 дымок, 1 гильза, 2 искра
};
struct LogLine {  // строка журнала событий
    string text;
    float t;
};
// погода: ветер, дождь, гроза; идёт только на поверхности, может продолжаться и ночью
struct Weather {
    int kind = 0;                 // 0 ясно, 1 ветер, 2 дождь, 3 гроза
    float wait = -1, left = 0;    // до следующей погоды / сколько ещё идёт текущая (игровые секунды)
    float wind = 0, rain = 0, storm = 0;  // плавные интенсивности 0..1
    float snow = 0;                       // 0..1: насколько игрок «в зимнем биоме» (плавно), дождь превращается в снег, ветер в метель
    float flash = 0, flash2 = -1, bolt = 0, nextBolt = 5;  // вспышка молнии, повторная вспышка, видимость разряда, до следующей
    float thunderIn = -1, thunderVol = 1, boltX = 0.5f, boltY = 0.6f;
    int thunderKind = 0;
    unsigned seed = 1;
};
struct IceCrack {  // трещина на льду под бегущим игроком: растёт за долю секунды и плавно исчезает
    V p;
    float age = 0, life = 5.0f;
    int n = 0;
    float a[7] = {0}, l[7] = {0}, bend[7] = {0};
};
struct G {
    int mode = -1;
    V p, back, face = V(0, 1);
    vector<V> trees;
    vector<Ent> en, vil, an;
    vector<Hut> huts;
    vector<Proj> proj;
    vector<EProj> eproj;
    vector<Flame> flames;
    vector<Drop> drops;
    vector<Ent> sharks;
    vector<Bush> bushes;
    vector<V> stones;
    vector<Deco> bigRocks, shells, deadSharks, riverPeb, twigs, isletDeco, stumps;
    vector<Acorn> acornList;
    vector<Wave> waves;
    vector<Chest> wchests;
    vector<int> owned;
    Cave caves[9];
    float swim = 0, waveT = 0;
    bool shark_warn = false;
    float hp = 100, fire = 100, t = 0, cd = 0, swing = 0, msg_t = 0, hurt_cd = 0, blk = 0, armor = 0;
    float cold = 0, hunger = 100, thirst = 100, stam = STAM_MAX, day = 0, end_t = 0;
    int wood = 0, cur = W_FISTS, kills = 0, molo = 0, arrows = 0, bullets = 0, rocks = 0, acorns = 0;
    bool plane = false, plane2 = false, crater = false, dead_snd = false;
    bool climb = false, scuba = false, card = false, gold = false, carry = false;
    bool warn_c = false, tired = false, warn_h = false, warn_t = false, drinking = false;
    bool boss_dead = false, timmy = false, fly_said = false;
    int note_open = -1;
    int ending = 0;  // 0 нет, 1 самолёт, 2 Тимми
    vector<DeathBag> bags;
    int scaled_day = 1, mini_day = 0;
    float dead_t = 0, nodrink_t = 0, play_t = 0;  // play_t — время игры (для «Чемпиона»)
    int cave_en0[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};  // сколько врагов было в пещерах в начале игры
    int flares = 0, expl = 0, thr = 0;  // thr: что бросает кнопка (0 молотов, 1 взрывчатка)
    bool inv_open = false;
    vector<Note> owNotes;  // записки на поверхности (пасхалка с котиком)
    bool cheat_open = false, c_god = false, c_inv = false, c_noclip = false, cheated = false;
    int c_speed = 50, c_dmg = 10;
    bool lighter = true;  // бесконечная зажигалка: включена / выключена
    int bars = 0, sodas = 0;  // батончики и газировка в инвентаре
    float stealth = 0;        // зелёная скрытная броня 0..100: чем больше, тем хуже тебя замечают
    float spray = 0, spray_snd = 0;  // запас лака для волос в секундах (10 на весь мир, не восполняется)
    vector<Flame> jets;       // короткие языки пламени огнемёта
    unsigned coll = 0, collW = 0;  // «Коллекционер»: что хоть раз побывало у игрока (предметы и оружие)
    Weather wx;                    // погода
    bool flashlight = false, flashOn = false;  // фонарик: найден / включён
    bool climbing = false;                      // игрок лезет по скальной стене
    float clm = 0;                              // фаза лазания (растёт при движении по стене)
    vector<LogLine> log;                        // журнал событий: все сообщения игры
    bool chatOn = true, chatNew = false;        // журнал показан / есть непрочитанное, пока он скрыт
    float chatScroll = 0;                       // на сколько строк пролистан вверх
    float atk_t = 0, atk_dur = 0.2f;            // анимация удара: сколько осталось / сколько длится
    int atk_flip = 0;                           // удары чередуют сторону
    float thr_t = 0, thr_dur = 0.3f;            // анимация броска
    bool thr_ex = false;                        // бросают взрывчатку (иначе молотов)
    bool pend_on = false;                       // бросок вылетит из руки в момент замаха
    float pend_t = 0;
    Proj pend_pr;
    vector<Fx> fx;                              // дымки, гильзы и искры
    vector<IceCrack> cracks;                    // трещины на льду
    V crackLast = V(-99999, -99999);            // где появилась последняя трещина
    float adren = 0, adren_cd = 0;             // адреналин: сколько ещё действует / перезарядка
    vector<WPick> wpicks;
    vector<Blast> blasts;
    string msg;
};
static G g;
static int state = 0;  // 0 меню, 1 игра, 2 справка, 3 настройки, 4 выбор сложности
static bool started = false;

// ---------- дни и сложность ----------
enum { DF_NORMAL = 0, DF_HARD, DF_CORE, DF_PEACE, DF_SECRET };
static int diff = DF_NORMAL;
// секретная сложность: все предметы Сложной и Хардкорной и чит-меню
static bool hardItems() { return diff == DF_HARD || diff == DF_CORE || diff == DF_SECRET; }
static bool coreItems() { return diff == DF_CORE || diff == DF_SECRET; }
static bool godOn() { return diff == DF_SECRET && g.c_god; }
static bool invisOn() { return diff == DF_SECRET && g.c_inv; }
// скрытная броня: во сколько раз сокращается дистанция, с которой игрока замечают (1.0 — без брони, 0.25 — при 100%)
static float stealthMul() { return 1.0f - 0.75f * clampf(g.stealth, 0.0f, 100.0f) / 100.0f; }
static bool noclipOn() { return diff == DF_SECRET && g.c_noclip; }
static float spdMul() { return diff == DF_SECRET ? g.c_speed / 50.0f : 1.0f; }  // 50 = обычная скорость
static float dmgMul() { return diff == DF_SECRET ? g.c_dmg / 10.0f : 1.0f; }    // 10 = обычный урон
static vector<Note>& noteList(int m) { return m < 0 ? g.owNotes : g.caves[m].notes; }
static int dayNum() { return (int)(g.day / 60.0f) + 1; }  // время идёт только вне пещер
// плавная «темнота» суток 0..1: закат 24–34 с, ночь до 52 с, рассвет 52–60 с
static float smooth01(float a, float b, float x) {
    float t = clampf((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}
static float darkK() {
    float ph = fmodf(g.day, 60.0f);
    return smooth01(24, 34, ph) * (1 - smooth01(52, 60, ph));
}
static float twiK() {  // тёплый свет заката и рассвета
    float ph = fmodf(g.day, 60.0f);
    if (ph >= 24 && ph < 34) return sinf(3.14159265f * (ph - 24) / 10.0f);
    if (ph >= 52) return sinf(3.14159265f * (ph - 52) / 8.0f);
    return 0;
}
static float diffMul() { return (diff == DF_HARD || diff == DF_CORE) ? 2.0f : 1.0f; }
// усиление врагов шагом раз в 2 дня: 1-й день x1.0, 2–3-й x1.5, 4–5-й x2.0 и так далее (здоровье и урон)
static float dayMul(int kind) {
    if (kind == K_NATIVE || kind == K_MUTANT || kind == K_MINI || kind == K_LARVA) return 1.0f + 0.5f * (float)(dayNum() / 2);
    return 1.0f;
}
static float dayHpMul(int kind) { return dayMul(kind); }  // здоровье растёт так же, как урон
static void rescaleEnt(Ent& e) {
    if (e.kind != K_NATIVE && e.kind != K_MUTANT && e.kind != K_MINI && e.kind != K_LARVA && e.kind != K_BOSS) return;
    float target = (e.kind == K_BOSS ? 1.0f : dayHpMul(e.kind)) * diffMul(), r = target / e.sm;
    if (fabsf(r - 1) < 0.001f) return;
    e.hp *= r;
    e.mx *= r;
    e.sm = target;
}
static void rescaleAll() {
    for (auto& e : g.en) rescaleEnt(e);
    for (auto& e : g.vil) rescaleEnt(e);
    for (auto& c : g.caves)
        for (auto& e : c.en) rescaleEnt(e);
}

// ---------- звук (объявления, реализация ниже) ----------
enum { S_GUN = 0, S_ARROW, S_SWING, S_HIT, S_THROW, S_BOOM, S_PICKUP, S_CHEST, S_ARMOR, S_HURT, S_DIE, S_CLICK, S_CRICKET, S_CRICKET2, S_SCREAM, S_SCREAM2, S_ACH, S_THUNDER, S_THUNDER2, S_CRACK, S_CRACK2, S_COUNT };
static void play(int id);

static void say(const string& s) {
    g.msg = s;
    g.msg_t = 3.5f;
    if (!g.log.empty() && g.log.back().text == s && g.t - g.log.back().t < 4.0f) {  // одинаковые подряд не плодим
        g.log.back().t = g.t;
        return;
    }
    g.log.push_back({s, g.t});
    if (g.log.size() > 200) g.log.erase(g.log.begin());
    if (!g.chatOn) g.chatNew = true;
}
// ---------- карта ----------
static bool onLand(V q) { return coastE(q) >= 0 || isletAt(q) >= 0; }  // основной остров или островок
// контуры острова в мировых координатах (для рисования): мелководье, песок, трава, снег и островки
static vector<V> POLY_SHALLOW, POLY_SAND, POLY_GRASS, POLY_SNOW;
static vector<V> ISL_SHALLOW[N_ISLETS], ISL_SAND[N_ISLETS];
static vector<V> clipPolyAbove(const vector<V>& in, float ymax) {  // оставляет часть многоугольника выше линии y = ymax
    vector<V> out;
    for (size_t i = 0; i < in.size(); i++) {
        V a = in[i], b = in[(i + 1) % in.size()];
        bool ia = a.y <= ymax, ib = b.y <= ymax;
        if (ia) out.push_back(a);
        if (ia != ib) out.push_back(V(a.x + (b.x - a.x) * (ymax - a.y) / (b.y - a.y), ymax));
    }
    return out;
}
static void initIsland() {
    static const float ia[N_ISLETS] = {25, 62, 100, 138, 178, 215, 255, 295, 335};      // направление от центра, градусы
    static const float id[N_ISLETS] = {560, 700, 480, 760, 560, 680, 520, 740, 640};    // расстояние от берега
    static const float ir[N_ISLETS] = {120, 170, 90, 210, 130, 160, 100, 190, 110};     // размер
    for (int i = 0; i < N_ISLETS; i++) {
        float th = ia[i] * 3.14159265f / 180.0f;
        V dir(cosf(th), sinf(th));
        float dist = coastR(th) + id[i] + ir[i];
        for (int k = 0; k < 40; k++) {  // отодвигаем, пока островок не окажется далеко от мысов
            bool ok = true;
            for (int j = 0; j < 16 && ok; j++) {
                float a = j * 0.3927f;
                if (coastE(ISLE_C + dir * dist + V(cosf(a), sinf(a)) * (ir[i] * 1.5f)) > -170) ok = false;
            }
            if (ok) break;
            dist += 40;
        }
        ISLETS[i].c = ISLE_C + dir * dist;
        ISLETS[i].r = ir[i];
        ISLETS[i].ph = 0.9f * i + 0.4f;
    }
    // яхта: в море за восточным берегом, подальше от островков
    static const float yo[5] = {0, 350, -350, 700, -700};
    for (int t = 0; t < 5; t++) {
        float yy = 2000 + yo[t], xc = 2000;
        for (float x = 6800; x > 2000; x -= 5)
            if (coastE(V(x, yy)) >= 0) {
                xc = x;
                break;
            }
        V c(xc + 560, yy);
        bool free = true;
        for (int i = 0; i < N_ISLETS; i++)
            if (vdist(c, ISLETS[i].c) < ISLETS[i].r + 520) free = false;
        YACHT_C = c;
        if (free) break;
    }
    DECKS[0] = {(int)YACHT_C.x - 150, (int)YACHT_C.y - 60, 300, 120};
    // грузовые контейнеры: на западном берегу, на ровном песке и не у реки
    auto yardAt = [&](float y, float& x0) {
        x0 = MAP_MIN - 200;
        for (float x = MAP_MIN - 200; x < 2000; x += 5)
            if (coastE(V(x, y + 120)) >= 25) {
                x0 = x;
                break;
            }
        for (int ix = 0; ix <= 3; ix++)
            for (int iy = 0; iy <= 5; iy++) {
                V q(x0 + ix * 50, y + iy * 48);
                float e = coastE(q);
                if (e < 10 || e > BEACH + 60 || inRiver(q, 80)) return false;
            }
        return true;
    };
    float bestX = 0, bestY = 2130;
    bool found = false;
    for (int k = 0; k < 40 && !found; k++) {
        float yy = 2130 + ((k + 1) / 2) * 60 * (k % 2 == 0 ? 1 : -1), x0;
        if (yardAt(yy, x0)) {
            bestX = x0;
            bestY = yy;
            found = true;
        }
    }
    if (!found) yardAt(bestY, bestX);
    SHORE_CONT = V(bestX, bestY);
    // многоугольники для рисования
    const int N = 384;
    vector<V> grass;
    POLY_SHALLOW.clear();
    POLY_SAND.clear();
    for (int i = 0; i < N; i++) {
        float th = -3.14159265f + 6.28318531f * i / N, r = coastR(th);
        V dir(cosf(th), sinf(th));
        POLY_SHALLOW.push_back(ISLE_C + dir * (r + 260));
        POLY_SAND.push_back(ISLE_C + dir * r);
        grass.push_back(ISLE_C + dir * (r - BEACH));
    }
    POLY_GRASS = grass;
    POLY_SNOW = clipPolyAbove(grass, (float)SNOW_Y);
    for (int k = 0; k < N_ISLETS; k++) {
        ISL_SHALLOW[k].clear();
        ISL_SAND[k].clear();
        for (int i = 0; i < 40; i++) {
            float th = -3.14159265f + 6.28318531f * i / 40, r = isletR(ISLETS[k], th);
            V dir(cosf(th), sinf(th));
            ISL_SHALLOW[k].push_back(ISLETS[k].c + dir * (r + 130));
            ISL_SAND[k].push_back(ISLETS[k].c + dir * r);
        }
    }
}
static bool inLake(V q, float pad = 0) {  // озёра и реки
    for (auto& l : LAKES)
        if (vdist(q, l.c) < l.r + pad) return true;
    return inRiver(q, pad);
}
// пляж: полоса песка вдоль края суши
static V beachPos(int dmin, int dmax) {
    V q;
    for (int tries = 0; tries < 30; tries++) {
        float th = rndf(-3.14159265f, 3.14159265f), d = (float)rnd(dmin, dmax);
        q = ISLE_C + V(cosf(th), sinf(th)) * (coastR(th) - d);
        if (!inRiver(q, 20)) break;
    }
    return q;
}
static bool inBeach(V q) {
    float e = coastE(q);
    if (e > 12 && e < BEACH - 12) return true;
    int i = isletAt(q);
    return i >= 0 && isletE(ISLETS[i], q) > 8;  // островок целиком из песка
}
static V randLand(int m) {  // случайная точка основного острова не ближе BEACH+m к берегу
    for (int i = 0; i < 400; i++) {
        V q((float)rnd((int)MAP_MIN, (int)MAP_MAX), (float)rnd((int)MAP_MIN, (int)MAP_MAX));
        if (coastE(q) >= BEACH + m) return q;
    }
    return SPAWN;
}
// зимний биом: суша севернее линии снега
static bool inSnowBiome(V q) { return coastE(q) > BEACH && q.y < SNOW_Y; }
// лёд: реки и озёра зимнего биома замёрзли, по ним можно ходить и бегать (устье в океан не замерзает)
static bool iceAt(V q) { return q.y < SNOW_Y && coastE(q) > 0 && inLake(q); }
// непроходимые горы: контур — треугольник горы без узкой полосы у подножия; игрок скользит вдоль контура
static void mountTri(const Mount& m, V t[3]) {
    float ma = 270 * m.k, mb = 190 * m.k, mt = 240 * m.k, foot = 34 * m.k;
    float apexY = m.c.y - mt, cutY = m.c.y + mb - foot, hw = ma * (cutY - apexY) / (mb + mt);
    t[0] = V(m.c.x - hw, cutY);
    t[1] = V(m.c.x, apexY);
    t[2] = V(m.c.x + hw, cutY);
}
static V closestOnSeg(V p, V a, V b) {
    V ab = b - a;
    float l2 = ab.x * ab.x + ab.y * ab.y;
    float t = l2 > 0 ? clampf(((p.x - a.x) * ab.x + (p.y - a.y) * ab.y) / l2, 0.0f, 1.0f) : 0.0f;
    return a + ab * t;
}
static V mountainPush(V q) {
    for (auto& m : MOUNTAINS) {
        V t[3];
        mountTri(m, t);
        V best = t[0];
        float bd = 1e9f;
        for (int e = 0; e < 3; e++) {
            V cp = closestOnSeg(q, t[e], t[(e + 1) % 3]);
            float d = vdist(q, cp);
            if (d < bd) {
                bd = d;
                best = cp;
            }
        }
        auto cr = [](V a, V b, V c) { return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x); };
        float c0 = cr(t[0], t[1], q), c1 = cr(t[1], t[2], q), c2 = cr(t[2], t[0], q);
        bool inside = (c0 >= 0 && c1 >= 0 && c2 >= 0) || (c0 <= 0 && c1 <= 0 && c2 <= 0);
        if (inside || bd < 12) {
            V dir = inside ? best - q : q - best;
            float l = vlen(dir);
            dir = l > 1e-4f ? dir * (1.0f / l) : V(0, 1);
            q = best + dir * 12.0f;
        }
    }
    return q;
}
static bool nearMountain(V q) {
    for (auto& m : MOUNTAINS)
        if (vdist(q, m.c) < 300 * m.k) return true;
    return false;
}
static vector<V> spotList() {
    return {CAVES_P[0], CAVES_P[1], CAVES_P[2], SPAWN, FIRE_P, PLANE_P, PLANE2_P, CRATER_P, CRATER_CAVE_P, BASE_DOOR_P, CAVE4_P};
}
static V randTree(int skip = -1) {  // skip — индекс дерева, которое пересаживаем
    static vector<V> sp = spotList();
    for (int tries = 0;; tries++) {
        V q = randLand(60);
        if (inLake(q, 70)) continue;  // подальше от берегов рек и озёр
        bool bad = false;
        for (auto& s0 : sp)
            if (vdist(q, s0) < 110) bad = true;
        if (vdist(q, CRATER_P) < CRATER_R + 50) bad = true;
        for (auto& v : VILLAGES)
            if (vdist(q, v) < 170) bad = true;
        if (bad || nearMountain(q)) continue;
        for (int i = 0; i < (int)g.trees.size() && !bad; i++)  // деревья не налезают друг на друга
            if (i != skip && vdist(q, g.trees[i]) < 52) bad = true;
        for (auto& r : g.bigRocks)
            if (vdist(q, r.p) < r.r + 38) bad = true;
        if (bad && tries < 400) continue;
        return q;
    }
}
static V freeSpot(int m, float pad) {
    static vector<V> sp = spotList();
    for (int i = 0; i < 200; i++) {
        V q = randLand(m);
        if (inLake(q, 20) || nearMountain(q) || vdist(q, CRATER_P) < CRATER_R + 20) continue;
        bool bad = false;
        for (auto& s0 : sp)
            if (vdist(q, s0) < pad) bad = true;
        for (auto& v : VILLAGES)
            if (vdist(q, v) < pad) bad = true;
        if (bad) continue;
        return q;
    }
    return randLand(m);
}

static Ent mk(V pos, int kind, int lvl = 0) {
    Ent e;
    e.p = pos;
    e.kind = kind;
    e.hp = e.mx = (kind == K_NATIVE) ? 40.0f : 60.0f + 15 * lvl;
    return e;
}
// личинка мини-босса: здоровья на 75% меньше, чем у обычного мутанта того же уровня
static Ent mkLarva(V pos, int lvl = 0) {
    Ent e;
    e.p = pos;
    e.kind = K_LARVA;
    e.hp = e.mx = 0.25f * (60.0f + 15 * lvl);
    return e;
}
static Ent mkmini(V pos, int lvl = 0) {
    Ent e;
    e.p = pos;
    e.kind = K_MINI;
    e.hp = e.mx = 140.0f + 30 * lvl;
    return e;
}
static Ent newAnimal(int kind, int lake = -1) {
    Ent a;
    a.kind = kind;
    a.lake = lake;
    a.var = rnd(0, 7);
    if (kind == K_BIRD) a.lake = lake >= 0 ? lake : rnd(0, 2);  // для птицы lake — номер расцветки
    if (kind == K_LIZARD) {  // вараны греются у рек
        bool found = false;
        for (int tries = 0; tries < 400 && !found; tries++) {
            const vector<V>& rv = RIVERS[rnd(0, (int)RIVERS.size() - 1)];
            size_t si = (size_t)rnd(0, (int)rv.size() - 2);
            V q = rv[si] + (rv[si + 1] - rv[si]) * rndf(0, 1) + vrot(V(rndf(RIVER_W / 2 + 14.0f, RIVER_W / 2 + 90.0f), 0), (float)rnd(0, 359));
            if (coastE(q) < BEACH + 40) continue;
            if (inRiver(q, 6) || inLake(q, 20) || vdist(q, CRATER_P) < CRATER_R + 30) continue;
            a.p = q;
            found = true;
        }
        if (!found) a.p = randLand(40);
    } else if (kind == K_FISH) {
        a.p = LAKES[lake].c + vrot(V(rndf(0, LAKES[lake].r * 0.7f), 0), (float)rnd(0, 359));
    } else if (kind == K_TURTLE) {
        if (lake >= 0 && lake < N_ISLETS) a.p = ISLETS[lake].c + vrot(V(rndf(0, ISLETS[lake].r * 0.6f), 0), (float)rnd(0, 359));  // черепаха с островка
        else a.p = beachPos(30, BEACH - 30);
    } else if (kind == K_RACCOON) {
        for (;;) {
            a.p = randLand(40);
            if (a.p.y < SNOW_Y - 40 && !inLake(a.p, 20)) break;
        }
    } else {
        for (;;) {
            a.p = randLand(40);
            if (!inLake(a.p, 20)) break;
        }
    }
    a.hp = a.mx = animalHp(kind);
    a.t = rndf(0, 2);
    return a;
}

static void makeLabDecor(Decor& d) {
    Rc hall = {560, 760, 980, 580}, boss = {470, 110, 1060, 400}, altar = {1740, 830, 200, 450};
    V avoid[5] = {ALTAR_P, COT_P, V(800, 1330), V(1000, 640), V(230, 1060)};
    auto pick = [&](const Rc& r) -> V {
        for (int i = 0; i < 80; i++) {
            V q((float)rnd(r.x, r.x + r.w), (float)rnd(r.y, r.y + r.h));
            bool ok = true;
            for (auto& a : avoid)
                if (vdist(q, a) <= 110) ok = false;
            if (ok) return q;
        }
        return V((float)(r.x + r.w / 2), (float)(r.y + r.h / 2));
    };
    struct RN {
        Rc r;
        int n;
    };
    for (RN rn : {RN{hall, 8}, RN{boss, 3}, RN{altar, 1}})
        for (int i = 0; i < rn.n; i++) {
            Corpse c;
            c.p = pick(rn.r);
            c.ang = rnd(0, 359);
            c.kind = rnd(0, 2) == 2 ? 1 : 0;
            c.trail = chance(0.5f) ? rnd(0, 359) : -1;
            d.corpses.push_back(c);
        }
    for (auto& c : d.corpses) d.blood.push_back({(int)c.p.x, (int)c.p.y, rnd(18, 30)});
    for (RN rn : {RN{hall, 7}, RN{boss, 4}, RN{altar, 2}})
        for (int i = 0; i < rn.n; i++) {
            V q = pick(rn.r);
            d.blood.push_back({(int)q.x, (int)q.y, rnd(10, 24)});
        }
    for (RN rn : {RN{hall, 5}, RN{boss, 4}})
        for (int i = 0; i < rn.n; i++) {
            V q = pick(rn.r);
            d.scorch.push_back({(int)q.x, (int)q.y, rnd(30, 55)});
        }
    for (RN rn : {RN{hall, 12}, RN{boss, 6}})
        for (int i = 0; i < rn.n; i++) {
            V q = pick(rn.r);
            d.glass.push_back({(int)q.x, (int)q.y, rnd(0, 359)});
        }
    for (RN rn : {RN{hall, 6}, RN{boss, 4}})
        for (int i = 0; i < rn.n; i++) {
            V q = pick(rn.r);
            d.pebbles.push_back({(int)q.x, (int)q.y, rnd(4, 8)});
        }
    int ci = rnd(0, 7);
    d.cardP = d.corpses[ci].p + V(24, 12);
    d.cardGot = false;
}

static Chest mkChest(float x, float y, int kind, int w = 0, int n = 0, int m = 0) {
    Chest c;
    c.p = V(x, y);
    c.kind = kind;
    c.w = w;
    c.n = n;
    c.m = m;
    return c;
}
// мутанты на открытом полу около точки c
static void bandIn(vector<Ent>& v, int m, int n, V c, float rad, int lvl) {
    for (int i = 0; i < n; i++) v.push_back(mk(floorNear(m, c, rad, 30), K_MUTANT, lvl));
}
static Chest chestIn(int m, float x, float y, int kind, int w = 0, int n = 0, int mm = 0) {
    V q = snapFloor(m, V(x, y), 26);
    return mkChest(q.x, q.y, kind, w, n, mm);
}
static V fl(int m, float x, float y, float need = 22) { return snapFloor(m, V(x, y), need); }

static void newGame() {
    g = G();
    g.p = g.back = SPAWN;
    g.owned = {W_FISTS};
    // пещера 1: стена-обрыв и альпинистский топор
    {
        Cave& c = g.caves[0];
        bandIn(c.en, 0, 5, V(900, 2250), 330, 0);
        c.en.push_back(mkmini(fl(0, 790, 1650, 30), 0));
        bandIn(c.en, 0, 2, V(940, 1030), 380, 0);
        bandIn(c.en, 0, 1, V(300, 820), 60, 0);
        bandIn(c.en, 0, 1, V(1520, 820), 60, 0);
        c.en.push_back(mkmini(fl(0, 430, 300, 40), 0));
        bandIn(c.en, 0, rnd(1, 2), V(430, 300), 200, 0);
        c.chests = {chestIn(0, 340, 230, CK_WEAPON, W_AXE), chestIn(0, 1290, 230, CK_MED, 0, 40),
                    chestIn(0, 1390, 200, CK_MOLO, 0, rnd(3, 5)), chestIn(0, 1500, 230, CK_AMMO, 0, 5, 8),
                    chestIn(0, 1390, 320, CK_SNACK, 0, 2, 2)};
        c.items = {Item{fl(0, 640, 2160), IT_CLIMB, false}};
        c.notes = {Note{fl(0, 700, 2190), NT_CLIMB}, Note{fl(0, 500, 260), NT_DRAW_LAKE}};
        c.torches = {fl(0, 300, 150), fl(0, 420, 150)};
    }
    // пещера 2: ворота, рычаг, камни и длинный извилистый путь к луку
    {
        Cave& c = g.caves[1];
        bandIn(c.en, 1, 7, V(900, 2850), 340, 1);
        c.en.push_back(mkmini(fl(1, 800, 2210, 30), 1));
        bandIn(c.en, 1, 2, V(900, 1720), 380, 1);
        bandIn(c.en, 1, 1, V(300, 1220), 60, 1);
        bandIn(c.en, 1, 2, V(1450, 1130), 150, 1);
        c.en.push_back(mk(fl(1, 1290, 690, 30), K_MUTANT, 1));
        c.en.push_back(mk(fl(1, 1190, 610, 30), K_MUTANT, 1));
        c.en.push_back(mkmini(fl(1, 1000, 190, 40), 1));
        bandIn(c.en, 1, rnd(1, 2), V(1000, 200), 260, 1);
        c.chests = {chestIn(1, 900, 140, CK_WEAPON, W_BOW), chestIn(1, 300, 900, CK_MED, 0, 40),
                    chestIn(1, 440, 880, CK_MOLO, 0, rnd(3, 5)), chestIn(1, 580, 900, CK_ARROWS, 0, rnd(10, 14)),
                    chestIn(1, 440, 1010, CK_SNACK, 0, 2, 2)};
        c.notes = {Note{fl(1, 1340, 1070), NT_LEVER}, Note{fl(1, 1200, 230), NT_DRAW_MOUNT}};
        c.stones = {fl(1, 1330, 1180), fl(1, 1460, 1210), fl(1, 1560, 1170), fl(1, 1400, 1250)};
        c.hasLever = true;
        c.lever = fl(1, 1450, 1050);
        c.torches = {fl(1, 900, 100), fl(1, 1060, 100)};
    }
    // пещера 3: подводные пути и акваланг
    {
        Cave& c = g.caves[2];
        bandIn(c.en, 2, 9, V(900, 2250), 340, 2);
        c.en.push_back(mkmini(fl(2, 900, 2130, 30), 2));
        c.en.push_back(mkmini(fl(2, 1350, 1000, 40), 2));
        bandIn(c.en, 2, rnd(1, 2), V(860, 790), 120, 2);
        c.chests = {chestIn(2, 1350, 980, CK_WEAPON, W_PISTOL), chestIn(2, 320, 960, CK_MED, 0, 40),
                    chestIn(2, 450, 930, CK_MOLO, 0, rnd(3, 5)), chestIn(2, 590, 960, CK_BULLETS, 0, rnd(18, 26)),
                    chestIn(2, 450, 1070, CK_SNACK, 0, 2, 2)};
        c.items = {Item{fl(2, 640, 2100), IT_SCUBA, false}};
        c.notes = {Note{fl(2, 720, 2060), NT_SCUBA}, Note{fl(2, 1450, 950), NT_DRAW_HUT}};
        c.torches = {fl(2, 1290, 860), fl(2, 1410, 860)};
    }
    // тропа к воронке: длинный извилистый путь
    {
        Cave& c = g.caves[3];
        for (V q : {V(900, 3990), V(740, 3730), V(960, 3520)}) c.en.push_back(mk(fl(3, q.x, q.y, 30), K_MUTANT, 1));
        bandIn(c.en, 3, 2, V(1250, 3250), 260, 1);
        for (V q : {V(1400, 2630), V(1520, 2280)}) c.en.push_back(mk(fl(3, q.x, q.y, 30), K_MUTANT, 1));
        bandIn(c.en, 3, 3, V(1050, 2040), 280, 1);
        c.en.push_back(mkmini(fl(3, 1050, 2040, 40), 1));
        for (V q : {V(720, 1800), V(720, 1540)}) c.en.push_back(mk(fl(3, q.x, q.y, 30), K_MUTANT, 1));
        bandIn(c.en, 3, 2, V(1100, 1130), 380, 1);
        c.chests = {chestIn(3, 1740, 2470, CK_MED, 0, 40)};
        c.torches = {fl(3, 1000, 4150), fl(3, 1100, 330, 40)};
    }
    for (int i = 0; i < 5; i++) g.caves[4].en.push_back(mk(V((float)rnd(450, 950), (float)rnd(300, 650)), K_MUTANT, 1));
    g.caves[4].en.push_back(mkmini(V(CW / 2, CH / 2 - 40), 3));
    g.caves[5].notes = {Note{V(1780, 1250), NT_DRAW_ALTAR}};  // рисунок алтаря в лаборатории
    g.caves[4].notes = {Note{V(1000, 640), NT_LORE}};  // записка в разбитом вертолёте
    // у вертолёта на дне воронки: мачете и припасы (патроны к сигнальной ракетнице на Сложной и выше, иначе патроны к пистолету)
    g.caves[4].chests = {mkChest(900, 690, CK_WEAPON, W_MACHETE),
                         hardItems() ? mkChest(1090, 690, CK_FLARES, 0, rnd(3, 4)) : mkChest(1090, 690, CK_BULLETS, 0, rnd(10, 16))};
    {
        Cave& c = g.caves[5];
        Ent b;
        b.p = V(1000, 250);
        b.hp = b.mx = 650;
        b.kind = K_BOSS;
        b.cd = 3.0f;
        b.dir = V(0, 1);
        c.en.push_back(b);
        makeLabDecor(c.decor);
    }
    {
        Cave& c = g.caves[7];
        c.en = {mk(fl(7, 830, 3260, 30), K_MUTANT, 3), mk(fl(7, 800, 2500, 40), K_MUTANT, 3), mk(fl(7, 700, 1660, 40), K_MUTANT, 3), mk(fl(7, 1000, 850, 40), K_MUTANT, 3)};
        c.stones = {fl(7, 300, 2490), fl(7, 1100, 1710)};
        c.hasLever = true;
        c.lever = fl(7, 800, 1500);
    }
    {
        Cave& c = g.caves[8];
        c.en = {mk(fl(8, 330, 1100, 30), K_MUTANT, 0), mk(fl(8, 860, 1050, 30), K_MUTANT, 0), mk(fl(8, 500, 460, 40), K_MUTANT, 0)};
        c.chests = {chestIn(8, 600, 190, CK_WEAPON, W_SLING), chestIn(8, 400, 260, CK_MED, 0, 40),
                    chestIn(8, 800, 260, CK_MOLO, 0, 2), chestIn(8, 600, 310, CK_ACORNS, 0, 8)};
        c.torches = {fl(8, 540, 150), fl(8, 660, 150)};
        c.notes = {Note{fl(8, 700, 420), NT_DRAW_PLANE}};  // маленькая пещера с рогаткой
        c.items = {Item{fl(8, 830, 420), IT_FLASH, false}};  // фонарик лежит прямо на полу
    }
    {  // лак для волос (огнемёт на 10 секунд): в закоулке одной случайной пещеры на весь мир
        static const int sc[4] = {0, 1, 2, 8};
        int k = sc[rnd(0, 3)];
        V q = NOOKS[k][rnd(0, (int)NOOKS[k].size() - 1)];
        g.caves[k].chests.push_back(chestIn(k, q.x, q.y, CK_WEAPON, W_SPRAY));
    }
    {  // жуткий декор внутри пещер: немного черепов, тел и камней в просторных залах, проходу не мешают
        static const int dm[6] = {0, 1, 2, 3, 7, 8};
        for (int m : dm) {
            Cave& c = g.caves[m];
            vector<V> avoid;
            for (auto& ch : c.chests) avoid.push_back(ch.p);
            for (auto& it : c.items) avoid.push_back(it.p);
            for (auto& nt : c.notes) avoid.push_back(nt.p);
            for (auto& tq : c.torches) avoid.push_back(tq);
            for (auto& st : c.stones) avoid.push_back(st);
            if (c.hasLever) avoid.push_back(c.lever);
            for (auto& pt : PORTALS[m]) avoid.push_back(pt.pos);
            avoid.push_back(ENTRY_SPAWN[m]);
            int want = m == 8 ? 5 : (m == 3 ? 6 : 8);
            for (int tries = 0; tries < 800 && (int)c.deco.size() < want; tries++) {
                V q((float)rnd(60, SIZE_W[m] - 60), (float)rnd(60, SIZE_H[m] - 60));
                if (!openFloor(m, q, 95)) continue;  // только просторные залы, не тоннели
                bool bad = false;
                for (auto& a : avoid)
                    if (vdist(q, a) < 90) bad = true;
                for (auto& d0 : c.deco)
                    if (vdist(q, d0.p) < 80) bad = true;
                if (bad) continue;
                Deco d;
                d.p = q;
                float t = rndf(0, 1);
                d.a = t < 0.4f ? 0 : (t < 0.65f ? 1 : 2);
                d.r = rnd(0, 359);
                c.deco.push_back(d);
            }
        }
    }
    for (int i = 0; i < 20; i++) g.an.push_back(newAnimal(K_RABBIT));
    for (int i = 0; i < 10; i++) g.an.push_back(newAnimal(K_DEER));
    for (int i = 0; i < 8; i++) g.an.push_back(newAnimal(K_RACCOON));
    for (int i = 0; i < 18; i++) g.an.push_back(newAnimal(K_TURTLE));
    for (int i = 0; i < 16; i++) g.an.push_back(newAnimal(K_BIRD));
    for (int i = 0; i < 12; i++) g.an.push_back(newAnimal(K_LIZARD));
    for (int i = 0; i < N_ISLETS; i++)
        for (int k = 0; k < 1 + (int)(ISLETS[i].r / 90); k++) g.an.push_back(newAnimal(K_TURTLE, i));  // черепахи на островках
    for (int i = 0; i < 6; i++) {
        int cnt = max(1, (int)((LAKES[i].r - 60) / 30.0f));
        for (int k = 0; k < cnt; k++) g.an.push_back(newAnimal(K_FISH, i));
    }
    for (auto& vc : VILLAGES) {
        for (int k = 0; k < 4; k++) {
            Hut h;
            h.p = vc + vrot(V(95, 0), (float)(90 * k + 45));
            g.huts.push_back(h);
        }
        for (int k = 0; k < 3; k++) {
            Ent n = mk(vc + vrot(V(40, 0), (float)(120 * k)), K_NATIVE);
            n.hasHome = true;
            n.home = vc;
            g.vil.push_back(n);
        }
    }
    g.huts[rnd(0, (int)g.huts.size() - 1)].molo = rnd(2, 5);
    {  // береговые поселения: по 3 хижины на сваях у воды и пара жителей, которые патрулируют рядом
        vector<V> centers;
        for (int tries = 0; tries < 800 && (int)centers.size() < 7; tries++) {
            float th = rndf(-3.14159265f, 3.14159265f);
            V c = ISLE_C + V(cosf(th), sinf(th)) * (coastR(th) - 62);
            bool bad = inRiver(c, 160) || inLake(c, 80) || vdist(c, SHORE_CONT + V(75, 120)) < 450;
            for (auto& o : centers)
                if (vdist(o, c) < 700) bad = true;
            V hp[3];
            float dth = 110.0f / max(1.0f, coastR(th));
            for (int k = 0; k < 3 && !bad; k++) {
                float tk = th + (k - 1) * dth;
                hp[k] = ISLE_C + V(cosf(tk), sinf(tk)) * (coastR(tk) - 62);
                if (inRiver(hp[k], 90) || coastE(hp[k]) < 35 || coastE(hp[k]) > 110) bad = true;
            }
            if (bad) continue;
            centers.push_back(c);
            for (int k = 0; k < 3; k++) {
                Hut h;
                h.p = hp[k];
                h.coastal = true;
                h.spear = k == 1;  // в средней хижине каждого поселения лежит копьё
                g.huts.push_back(h);
            }
            for (int k = 0; k < 2; k++) {
                Ent n = mk(c + vrot(V(50, 0), (float)(180 * k + 30)), K_NATIVE);
                n.hasHome = true;
                n.home = c;
                g.vil.push_back(n);
            }
        }
    }
    for (int i = 0; i < 36; i++) {
        Bush b;
        b.p = freeSpot(60, 110);
        g.bushes.push_back(b);
    }
    for (int i = 0; i < 76; i++) g.stones.push_back(freeSpot(-60, 70));
    // большие камни: у берега и вокруг входов в пещеры, без наложений
    auto rockOk = [&](V q, int r) {
        for (auto& o : g.bigRocks)
            if (vdist(q, o.p) < r + o.r + 16) return false;
        if (inLake(q, r + 20)) return false;
        for (auto& v : VILLAGES)
            if (vdist(q, v) < r + 120) return false;
        return true;
    };
    for (int i = 0, tries = 0; i < 30 && tries < 600; tries++) {
        Deco d;
        d.p = beachPos(20, BEACH - 20);
        d.r = rnd(18, 34);
        d.a = rnd(0, 2);
        if (!rockOk(d.p, d.r)) continue;
        g.bigRocks.push_back(d);
        i++;
    }
    const V cavePts[5] = {CAVES_P[0], CAVES_P[1], CAVES_P[2], CRATER_CAVE_P, CAVE4_P};
    for (const V& cp : cavePts)
        for (int k = 0, put = 0; k < 60 && put < 3; k++) {
            Deco d;
            d.r = rnd(22, 38);
            d.a = rnd(0, 2);
            d.p = cp + vrot(V((float)rnd(95, 150), 0), (float)rnd(0, 359));  // вход остаётся свободным
            if (vdist(d.p, CRATER_P) < CRATER_R + d.r + 10 || !rockOk(d.p, d.r)) continue;
            bool nearSpot = false;
            for (auto& s0 : spotList())
                if (vdist(s0, cp) > 1 && vdist(d.p, s0) < d.r + 90) nearSpot = true;
            if (nearSpot) continue;
            g.bigRocks.push_back(d);
            put++;
        }
    for (int i = 0; i < 560; i++) g.trees.push_back(randTree());
    for (int i = 0; i < 42; i++) {  // веточки на земле (в 3.5 раза меньше)
        Deco t;
        for (int k = 0; k < 20; k++) {
            t.p = freeSpot(60, 50);
            bool bad = false;
            for (auto& tr : g.trees)
                if (vdist(t.p, tr) < 34) bad = true;
            if (!bad) break;
        }
        t.a = rnd(0, 359);
        t.r = rnd(10, 18);
        g.twigs.push_back(t);
    }
    {  // пеньки для красоты: свой генератор, чтобы не менять расстановку остального мира
        mt19937 sr(777u);
        static vector<V> sp = spotList();
        auto sf = [&]() { return (float)(sr() % 100000u) / 100000.0f; };
        for (int tries = 0; tries < 6000 && (int)g.stumps.size() < 48; tries++) {
            V q(MAP_MIN + sf() * (MAP_MAX - MAP_MIN), MAP_MIN + sf() * (MAP_MAX - MAP_MIN));
            if (coastE(q) < BEACH + 60 || inLake(q, 70) || nearMountain(q) || vdist(q, CRATER_P) < CRATER_R + 50) continue;
            bool bad = false;
            for (auto& s0 : sp)
                if (vdist(q, s0) < 110) bad = true;
            for (auto& v : VILLAGES)
                if (vdist(q, v) < 170) bad = true;
            for (auto& tr : g.trees)
                if (vdist(q, tr) < 46) bad = true;
            for (auto& r : g.bigRocks)
                if (vdist(q, r.p) < r.r + 38) bad = true;
            for (auto& d : g.stumps)
                if (vdist(q, d.p) < 80) bad = true;
            if (bad) continue;
            Deco d;
            d.p = q;
            d.a = ((int)(q.x * 7.0f) * 31 + (int)(q.y * 13.0f)) & 0x7fffffff;
            g.stumps.push_back(d);
        }
    }
    for (auto& rv : RIVERS)  // камешки на берегах рек и в воде
        for (size_t i = 0; i + 1 < rv.size(); i++) {
            int n = (int)(vdist(rv[i], rv[i + 1]) / 55);
            V dir = vnorm(rv[i + 1] - rv[i]), nrm(-dir.y, dir.x);
            for (int k = 0; k < n; k++) {
                V a = rv[i] + (rv[i + 1] - rv[i]) * rndf(0, 1);
                Deco d;
                bool bank = chance(0.6f);
                float off = bank ? (RIVER_W / 2 + rndf(4, 22)) * (chance(0.5f) ? 1.0f : -1.0f) : rndf(-RIVER_W / 3.0f, RIVER_W / 3.0f);
                d.p = a + nrm * off;
                d.r = rnd(3, bank ? 7 : 6);
                d.a = bank ? 0 : 1;
                if (coastE(d.p) < 20) continue;  // у океана камешков нет
                g.riverPeb.push_back(d);
            }
        }
    for (int i = 0; i < 110; i++) {
        Deco d;
        d.p = beachPos(10, BEACH - 10);
        d.r = rnd(4, 7);
        d.a = rnd(0, 3);
        g.shells.push_back(d);
    }
    for (int i = 0; i < 9; i++) {
        Deco d;
        d.p = beachPos(35, 110);
        d.a = rnd(0, 359);
        g.deadSharks.push_back(d);
    }
    for (int i = 0; i < N_ISLETS; i++) {  // островки: выброшенные акулы, камни, ракушки, пальмы и коряги
        const Islet& is = ISLETS[i];
        auto spot = [&](float maxK) {
            float th = rndf(-3.14159265f, 3.14159265f);
            return is.c + V(cosf(th), sinf(th)) * (rndf(0.0f, maxK) * isletR(is, th));
        };
        if (is.r >= 100) {
            Deco d;
            d.p = spot(0.6f);
            d.a = rnd(0, 359);
            g.deadSharks.push_back(d);
        }
        for (int k = 0; k < 1 + (int)(is.r / 55); k++) {
            Deco d;
            d.p = spot(0.8f);
            d.r = rnd(12, 24);
            d.a = rnd(0, 2);
            g.bigRocks.push_back(d);
        }
        for (int k = 0; k < 4; k++) {
            Deco d;
            d.p = spot(0.85f);
            d.r = rnd(4, 7);
            d.a = rnd(0, 3);
            g.shells.push_back(d);
        }
        for (int k = 0; k < 1 + (int)(is.r / 70); k++) {  // пальмы (a = 0) и коряги (a = 1)
            Deco d;
            d.p = spot(0.6f);
            d.r = rnd(0, 359);
            d.a = k % 3 == 2 ? 1 : 0;
            g.isletDeco.push_back(d);
        }
    }
    for (int i = 0; i < 90; i++) {
        Acorn a;
        a.p = freeSpot(60, 60);
        g.acornList.push_back(a);
    }
    // яхта справа (нужно доплыть) и грузовые контейнеры на западном берегу: лежит припас
    g.wchests = {mkChest(YACHT_C.x - 90, YACHT_C.y, CK_MED, 0, 40), mkChest(YACHT_C.x - 10, YACHT_C.y + 25, CK_MOLO, 0, rnd(3, 5)),
                 mkChest(YACHT_C.x + 70, YACHT_C.y, CK_BULLETS, 0, rnd(12, 18)), mkChest(YACHT_C.x, YACHT_C.y - 35, CK_SNACK, 0, 2, 2),
                 mkChest(SHORE_CONT.x + 82, SHORE_CONT.y + 30, CK_MED, 0, 40),
                 mkChest(SHORE_CONT.x + 82, SHORE_CONT.y + 85, CK_MOLO, 0, rnd(3, 5)),
                 mkChest(SHORE_CONT.x + 82, SHORE_CONT.y + 140, CK_ARROWS, 0, rnd(12, 18)),
                 mkChest(SHORE_CONT.x + 82, SHORE_CONT.y + 195, CK_SNACK, 0, 2, 2)};
    if (hardItems()) {
        V kp = randLand(150);  // катана: случайное место, но не рядом со спавном
        for (int i = 0; i < 300; i++) {
            kp = freeSpot(150, 100);
            if (vdist(kp, SPAWN) > 1200) break;
        }
        g.wpicks.push_back({kp, WP_KATANA, false});
        g.wpicks.push_back({FLARE_P, WP_FLARE, false});  // сигнальный пистолет (4 патрона)
    }
    if (coreItems()) {
        auto toExpl = [](Chest& c) {  // 33%: взрывчатка вместо молотова
            if (c.kind == CK_MOLO && chance(0.33f)) {
                c.kind = CK_EXPL;
                c.n = max(2, (c.n + 1) / 2);
            }
        };
        for (auto& c : g.caves)
            for (auto& ch : c.chests) toExpl(ch);
        for (auto& ch : g.wchests) toExpl(ch);
        for (auto& h : g.huts)
            if (h.molo > 0 && chance(0.33f)) {
                h.expl = max(2, (h.molo + 1) / 2);
                h.molo = 0;
            }
        int si;
        do si = rnd(0, (int)g.huts.size() - 1);
        while (g.huts[si].molo > 0 || g.huts[si].expl > 0 || g.huts[si].coastal);
        g.huts[si].saw = true;  // бензопила — в одной случайной хижине на весь мир
    }
    if (diff == DF_CORE) {  // арбалет: в одной случайной хижине на весь мир (только Хардкор), не в хижине с бензопилой
        int xi = -1;
        for (int t = 0; t < 300 && xi < 0; t++) {
            int c = rnd(0, (int)g.huts.size() - 1);
            if (g.huts[c].molo == 0 && g.huts[c].expl == 0 && !g.huts[c].saw && !g.huts[c].coastal) xi = c;
        }
        for (int c = 0; c < (int)g.huts.size() && xi < 0; c++)
            if (!g.huts[c].saw && !g.huts[c].coastal) xi = c;
        if (xi >= 0) g.huts[xi].xbow = true;
    }
    if (diff == DF_PEACE) {  // мирный режим: врагов нет совсем (босс «уже побеждён»)
        g.vil.clear();
        for (auto& c : g.caves) c.en.clear();
        g.boss_dead = true;
        g.caves[5].girl.exists = true;
        g.caves[5].girl.p = V(1000, 250);
        g.caves[5].girl.state = 0;
    }
    V catP = freeSpot(60, 80);  // пасхалка: особый рисунок с котиком в случайном месте
    for (int i = 0; i < 80; i++) {
        bool bad = vdist(catP, SPAWN) < 600;
        for (auto& tr : g.trees)
            if (vdist(catP, tr) < 40) bad = true;
        if (!bad) break;
        catP = freeSpot(60, 80);
    }
    g.owNotes = {Note{catP, NT_CAT}};
    for (int i = 0; i < 9; i++) g.cave_en0[i] = (int)g.caves[i].en.size();  // для достижения «Эхо криков»
    rescaleAll();
}


// ---------- окно и рисование ----------
static SDL_Window* win = nullptr;
static SDL_Renderer* ren = nullptr;
static int W = 1080, H = 1920;
static int g_alpha = 255;  // общий множитель прозрачности (невидимость игрока)
static inline void setc(Col c) { SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, (Uint8)(c.a * g_alpha / 255)); }
static SDL_BlendMode g_blend = SDL_BLENDMODE_BLEND;  // текущий режим смешивания (лишние переключения пропускаем)
static void blendMode(SDL_BlendMode m) {
    if (m == g_blend) return;
    g_blend = m;
    SDL_SetRenderDrawBlendMode(ren, m);
}
// ---------- кэш текстур эффектов: диск, радиальный градиент и конус фонарика создаются один раз ----------
static SDL_Texture *texDisc = nullptr, *texRad = nullptr, *texCone = nullptr;
static const int CONE_TW = 256, CONE_TH = 190;  // конус: 256 по длине луча, 190 в ширину (±0.37 длины)
static const float CONE_SPAN = 0.74f;           // полная ширина текстуры конуса в долях длины луча
static SDL_Texture* makeFxTex(int w, int h, const vector<Uint32>& px) {
    SDL_Texture* t = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (!t) return nullptr;
    SDL_UpdateTexture(t, nullptr, px.data(), w * 4);
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    return t;
}
static void initFxTextures() {
    SDL_SetHint("SDL_RENDER_SCALE_QUALITY", "1");  // линейная фильтрация только для этих текстур (текст рисуется 1:1)
    {  // белый диск с мягкой кромкой в 1 пиксель
        const int N = 256;
        vector<Uint32> px(N * N);
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++) {
                float d = hypotf(x + 0.5f - N / 2.0f, y + 0.5f - N / 2.0f);
                int a = (int)(clampf(N / 2.0f - d + 0.5f, 0.0f, 1.0f) * 255);
                px[y * N + x] = ((Uint32)a << 24) | 0x00FFFFFFu;
            }
        texDisc = makeFxTex(N, N, px);
    }
    {  // радиальный градиент: яркость падает линейно от центра к краю (для света костра, зажигалки, факелов)
        const int N = 128;
        vector<Uint32> px(N * N);
        for (int y = 0; y < N; y++)
            for (int x = 0; x < N; x++) {
                float d = hypotf(x + 0.5f - N / 2.0f, y + 0.5f - N / 2.0f) / (N / 2.0f);
                int a = (int)(clampf(1.0f - d, 0.0f, 1.0f) * 255);
                px[y * N + x] = ((Uint32)a << 24) | 0x00FFFFFFu;
            }
        texRad = makeFxTex(N, N, px);
    }
    {  // конус фонарика: вершина в середине левого края, ось луча вдоль X; яркость = сумма двух вложенных секторов
        vector<Uint32> px(CONE_TW * CONE_TH);
        auto soft = [](float ang, float half) { return 1.0f - clampf((ang - half * 0.72f) / (half * 0.28f), 0.0f, 1.0f); };
        for (int y = 0; y < CONE_TH; y++)
            for (int x = 0; x < CONE_TW; x++) {
                float fx = (x + 0.5f) / CONE_TW, fy = ((y + 0.5f) / CONE_TH - 0.5f) * CONE_SPAN;  // в долях длины луча R
                float d = sqrtf(fx * fx + fy * fy), ang = fabsf(atan2f(fy, fx));
                float b0 = d < 0.88f ? 6.0f * (1.0f - d / 0.88f) * soft(ang, 0.42f) : 0.0f;  // широкий мягкий край
                float b1 = d < 1.0f ? 6.0f * (1.0f - d) * soft(ang, 0.22f) : 0.0f;           // яркая сердцевина
                int a = (int)(clampf((b0 + b1) / 12.0f, 0.0f, 1.0f) * 255);
                px[y * CONE_TW + x] = ((Uint32)a << 24) | 0x00FFFFFFu;
            }
        texCone = makeFxTex(CONE_TW, CONE_TH, px);
    }
    SDL_SetHint("SDL_RENDER_SCALE_QUALITY", "0");
}
static void freeFxTextures() {
    if (texDisc) SDL_DestroyTexture(texDisc);
    if (texRad) SDL_DestroyTexture(texRad);
    if (texCone) SDL_DestroyTexture(texCone);
    texDisc = texRad = texCone = nullptr;
}
// эллипс/круг одной текстурой: цвет и прозрачность берём из Col, режим смешивания — текущий
static inline bool discTexDraw(int x, int y, int w, int h, Col c) {
    if (!texDisc) return false;
    SDL_SetTextureColorMod(texDisc, c.r, c.g, c.b);
    SDL_SetTextureAlphaMod(texDisc, (Uint8)(c.a * g_alpha / 255));
    SDL_SetTextureBlendMode(texDisc, g_blend);
    SDL_Rect r = {x, y, w, h};
    SDL_RenderCopy(ren, texDisc, nullptr, &r);
    return true;
}
// мягкий радиальный свет (аддитивно): в центре яркость peak, к краю плавно до нуля
static void radialLight(int cx, int cy, int r, Col peak) {
    if (r <= 0 || cx + r < 0 || cx - r > W || cy + r < 0 || cy - r > H) return;
    if (!texRad) return;
    SDL_SetTextureColorMod(texRad, peak.r, peak.g, peak.b);
    SDL_SetTextureAlphaMod(texRad, 255);
    SDL_SetTextureBlendMode(texRad, SDL_BLENDMODE_ADD);
    SDL_Rect d = {cx - r, cy - r, 2 * r, 2 * r};
    SDL_RenderCopy(ren, texRad, nullptr, &d);
}

static void frect(int x, int y, int w, int h, Col c) {
    if (w <= 0 || h <= 0) return;
    setc(c);
    SDL_Rect r = {x, y, w, h};
    SDL_RenderFillRect(ren, &r);
}
static void orect(int x, int y, int w, int h, Col c, int t = 1) {
    frect(x, y, w, t, c);
    frect(x, y + h - t, w, t, c);
    frect(x, y, t, h, c);
    frect(x + w - t, y, t, h, c);
}
// строки заливки собираем в один вызов отрисовки (так быстрее на телефоне)
static vector<SDL_Rect> spans;
static inline void addSpan(int x1, int x2, int y, int h) {
    if (x2 < x1 || y >= H || y + h <= 0) return;
    spans.push_back(SDL_Rect{x1, y, x2 - x1 + 1, h});
}
static void flushSpans(Col c) {
    if (spans.empty()) return;
    setc(c);
    SDL_RenderFillRects(ren, spans.data(), (int)spans.size());
    spans.clear();
}
static void fcircle(int cx, int cy, int r, Col c) {
    if (r <= 0) return;
    if (cx + r < 0 || cx - r > W || cy + r < 0 || cy - r > H) return;
    if (r <= 2) {
        frect(cx - r, cy - r, 2 * r + 1, 2 * r + 1, c);
        return;
    }
    if (r >= 36 && discTexDraw(cx - r, cy - r, 2 * r + 1, 2 * r + 1, c)) return;  // крупный круг: один вызов вместо сотен строк
    int step = r >= 24 ? 2 : 1;
    for (int dy = -r; dy <= r; dy += step) {
        float dyc = dy + (step - 1) * 0.5f;
        int dx = (int)sqrtf(max(0.0f, r * r - dyc * dyc));
        addSpan(cx - dx, cx + dx, cy + dy, min(step, r - dy + 1));
    }
    flushSpans(c);
}
static void ocircle(int cx, int cy, int r, int w, Col c) {
    if (r <= 0) return;
    if (w >= r) {
        fcircle(cx, cy, r, c);
        return;
    }
    if (cx + r < 0 || cx - r > W || cy + r < 0 || cy - r > H) return;
    int ri = r - w, step = r >= 24 ? 2 : 1;
    for (int dy = -r; dy <= r; dy += step) {
        float dyc = dy + (step - 1) * 0.5f;
        int h = min(step, r - dy + 1);
        int dxo = (int)sqrtf(max(0.0f, r * r - dyc * dyc));
        if (fabsf(dyc) < ri) {
            int dxi = (int)sqrtf(max(0.0f, ri * ri - dyc * dyc));
            addSpan(cx - dxo, cx - dxi, cy + dy, h);
            addSpan(cx + dxi, cx + dxo, cy + dy, h);
        } else {
            addSpan(cx - dxo, cx + dxo, cy + dy, h);
        }
    }
    flushSpans(c);
}
static void fellipse(int x, int y, int w, int h, Col c) {
    if (w <= 0 || h <= 0) return;
    if (x > W || x + w < 0 || y > H || y + h < 0) return;
    if (min(w, h) >= 24 && max(w, h) >= 48 && discTexDraw(x, y, w, h, c)) return;  // крупный эллипс одной текстурой
    float rx = w / 2.0f, ry = h / 2.0f, cx = x + rx;
    int step = h >= 48 ? 2 : 1;
    for (int j = 0; j < h; j += step) {
        float dy = (j + step * 0.5f - ry) / ry;
        float dx = sqrtf(max(0.0f, 1 - dy * dy)) * rx;
        addSpan((int)(cx - dx), (int)(cx + dx), y + j, min(step, h - j));
    }
    flushSpans(c);
}
// заливка многоугольника строками; для контуров со многими вершинами идём по рёбрам, а не проверяем каждое ребро в каждой строке
static vector<vector<float>> polyRows;
static void fpolyCore(const V* p, size_t n, Col c) {
    if (n < 3) return;
    float miny = p[0].y, maxy = p[0].y;
    for (size_t i = 1; i < n; i++) {
        miny = min(miny, p[i].y);
        maxy = max(maxy, p[i].y);
    }
    int step = (maxy - miny) > 120 ? 2 : 1;
    int y0 = max((int)ceilf(miny), 0), y1 = min((int)floorf(maxy), H - 1);
    if (y1 < y0) return;
    static vector<float> xs;
    if (n <= 12) {
        for (int y = y0; y <= y1; y += step) {
            xs.clear();
            for (size_t i = 0; i < n; i++) {
                V a = p[i], b = p[(i + 1) % n];
                if ((a.y <= y && b.y > y) || (b.y <= y && a.y > y)) xs.push_back(a.x + (y - a.y) / (b.y - a.y) * (b.x - a.x));
            }
            sort(xs.begin(), xs.end());
            for (size_t k = 0; k + 1 < xs.size(); k += 2) addSpan((int)xs[k], (int)xs[k + 1], y, step);
        }
    } else {
        int rows = (y1 - y0) / step + 1;
        if ((int)polyRows.size() < rows) polyRows.resize(rows);
        for (int r = 0; r < rows; r++) polyRows[r].clear();
        for (size_t i = 0; i < n; i++) {
            V a = p[i], b = p[(i + 1) % n];
            if (a.y == b.y) continue;
            float lo = min(a.y, b.y), hi = max(a.y, b.y);
            int r0 = max((int)ceilf((lo - y0) / step), 0), r1 = min((int)ceilf((hi - y0) / step) - 1, rows - 1);
            for (int r = r0; r <= r1; r++) {
                float y = (float)(y0 + r * step);
                polyRows[r].push_back(a.x + (y - a.y) / (b.y - a.y) * (b.x - a.x));
            }
        }
        for (int r = 0; r < rows; r++) {
            vector<float>& v = polyRows[r];
            sort(v.begin(), v.end());
            for (size_t k = 0; k + 1 < v.size(); k += 2) addSpan((int)v[k], (int)v[k + 1], y0 + r * step, step);
        }
    }
    flushSpans(c);
}
static void fpoly(const vector<V>& p, Col c) { fpolyCore(p.data(), p.size(), c); }
static void fpoly(initializer_list<V> p, Col c) { fpolyCore(p.begin(), p.size(), c); }  // без выделения памяти
static void line(float x1, float y1, float x2, float y2, int w, Col c) {
    if (w <= 1) {
        setc(c);
        SDL_RenderDrawLine(ren, (int)x1, (int)y1, (int)x2, (int)y2);
        return;
    }
    V d = vnorm(V(x2 - x1, y2 - y1)), n(-d.y, d.x);
    float h = w / 2.0f;
    V q[4] = {V(x1 + n.x * h, y1 + n.y * h), V(x2 + n.x * h, y2 + n.y * h), V(x2 - n.x * h, y2 - n.y * h), V(x1 - n.x * h, y1 - n.y * h)};
    fpolyCore(q, 4, c);
}
static void polylineN(const V* p, size_t n, int w, Col c) {
    for (size_t i = 0; i + 1 < n; i++) line(p[i].x, p[i].y, p[i + 1].x, p[i + 1].y, w, c);
}
static void polyline(const vector<V>& p, int w, Col c) { polylineN(p.data(), p.size(), w, c); }
static void polyline(initializer_list<V> p, int w, Col c) { polylineN(p.begin(), p.size(), w, c); }
static void opolyN(const V* p, size_t n, int w, Col c) {
    for (size_t i = 0; i < n; i++) line(p[i].x, p[i].y, p[(i + 1) % n].x, p[(i + 1) % n].y, w, c);
}
static void opoly(const vector<V>& p, int w, Col c) { opolyN(p.data(), p.size(), w, c); }

// ---------- текст (SDL2_ttf) ----------
struct Font {
    TTF_Font* f = nullptr;
    int h = 20;
};
static Font fsmall, fnorm, fbig, fhuge, fdead;
static bool CYR = false;
struct TexE {
    SDL_Texture* t;
    int w, h;
};
static unordered_map<uint64_t, TexE> texCache;

static TexE getText(Font& f, const string& s, Col c) {
    uint64_t k = 1469598103934665603ull;  // FNV-1a по тексту, шрифту и цвету
    for (unsigned char ch : s) k = (k ^ ch) * 1099511628211ull;
    k = (k ^ (uint64_t)(uintptr_t)f.f) * 1099511628211ull;
    k = (k ^ (uint64_t)(((unsigned)c.r << 16) | ((unsigned)c.g << 8) | c.b)) * 1099511628211ull;
    k = (k ^ (uint64_t)s.size()) * 1099511628211ull;
    auto it = texCache.find(k);
    if (it != texCache.end()) return it->second;
    if (texCache.size() > 450) {
        for (auto& e : texCache) SDL_DestroyTexture(e.second.t);
        texCache.clear();
    }
    TexE e = {nullptr, 0, 0};
    if (f.f && !s.empty()) {
        SDL_Color sc = {c.r, c.g, c.b, 255};
        SDL_Surface* sf = TTF_RenderUTF8_Blended(f.f, s.c_str(), sc);
        if (sf) {
            e.t = SDL_CreateTextureFromSurface(ren, sf);
            e.w = sf->w;
            e.h = sf->h;
            SDL_FreeSurface(sf);
        }
    }
    texCache[k] = e;
    return e;
}
static int textW(Font& f, const string& s) {
    if (!f.f || s.empty()) return 0;
    int w = 0, h = 0;
    TTF_SizeUTF8(f.f, s.c_str(), &w, &h);
    return w;
}
static void text(Font& f, const string& s, int x, int y, Col c) {
    TexE e = getText(f, s, c);
    if (!e.t) return;
    SDL_Rect r = {x, y, e.w, e.h};
    SDL_RenderCopy(ren, e.t, nullptr, &r);
}
static void textC(Font& f, const string& s, Col c, float cx, float cy) {
    TexE e = getText(f, s, c);
    if (!e.t) return;
    SDL_Rect r = {(int)(cx - e.w / 2), (int)(cy - e.h / 2), e.w, e.h};
    SDL_RenderCopy(ren, e.t, nullptr, &r);
}
// перенос строки по ширине (в символах UTF-8 считаем по пикселям)
static vector<string> wrapText(Font& f, const string& s, int maxw) {
    vector<string> out;
    string cur, word;
    auto flushWord = [&]() {
        if (word.empty()) return;
        string t = cur.empty() ? word : cur + " " + word;
        if (!cur.empty() && textW(f, t) > maxw) {
            out.push_back(cur);
            cur = word;
        } else {
            cur = t;
        }
        word.clear();
    };
    for (char ch : s) {
        if (ch == ' ')
            flushWord();
        else
            word += ch;
    }
    flushWord();
    if (!cur.empty()) out.push_back(cur);
    return out;
}

static bool openFonts() {
    vector<string> cands = {"/system/fonts/Roboto-Regular.ttf", "/system/fonts/NotoSans-Regular.ttf",
                            "/system/fonts/DroidSans.ttf", "/system/fonts/RobotoStatic-Regular.ttf",
                            "/system/fonts/SamsungOne-400.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"};
    string chosen;
    for (auto& p : cands) {
        TTF_Font* t = TTF_OpenFont(p.c_str(), 24);
        if (!t) continue;
        bool cyr = TTF_GlyphIsProvided(t, 0x0416) != 0;
        TTF_CloseFont(t);
        chosen = p;
        if (cyr) {
            CYR = true;
            break;
        }
    }
    if (chosen.empty()) return false;
    auto open = [&](Font& f, int size) {
        f.f = TTF_OpenFont(chosen.c_str(), size);
        f.h = f.f ? TTF_FontHeight(f.f) : size;
    };
    int Hf = max(H, (int)(min(W, H) * 1.3f));  // в альбомном режиме шрифты не мельчают
    open(fsmall, max(20, Hf / 46));
    open(fnorm, max(26, Hf / 32));
    open(fbig, max(40, Hf / 18));
    open(fhuge, max(60, Hf / 11));
    // красивый шрифт для экрана смерти (с кириллицей)
    static const char* dc[] = {"/system/fonts/NotoSerif-BoldItalic.ttf", "/system/fonts/NotoSerif-Bold.ttf", "/system/fonts/DroidSerif-BoldItalic.ttf", "/system/fonts/DroidSerif-Bold.ttf", "/system/fonts/DancingScript-Bold.ttf"};
    fdead.f = nullptr;
    for (const char* pth : dc) {
        TTF_Font* t = TTF_OpenFont(pth, max(70, Hf / 9));
        if (!t) continue;
        if (CYR && !TTF_GlyphIsProvided(t, 0x0416)) {
            TTF_CloseFont(t);
            continue;
        }
        fdead.f = t;
        fdead.h = TTF_FontHeight(t);
        break;
    }
    if (!fdead.f) open(fdead, max(70, Hf / 9));
    return fnorm.f != nullptr;
}
static void reopenFonts() {  // после поворота экрана
    for (auto& e : texCache) SDL_DestroyTexture(e.second.t);
    texCache.clear();
    for (Font* f : {&fsmall, &fnorm, &fbig, &fhuge, &fdead})
        if (f->f) {
            TTF_CloseFont(f->f);
            f->f = nullptr;
        }
    openFonts();
}


// ---------- настройки ----------
static bool sound_on = true, show_fps = false;
static int music_vol = 7, sfx_vol = 10, gfx = 1, ui_size = 1;

static string settingsPath() {
    string p = "forest_settings.txt";
    char* pref = SDL_GetPrefPath("forest", "game");
    if (pref) {
        p = string(pref) + "forest_settings.txt";
        SDL_free(pref);
    }
    return p;
}
static void saveSettings() {
    FILE* f = fopen(settingsPath().c_str(), "w");
    if (!f) return;
    fprintf(f, "lang=%d\nsound=%d\nmusic=%d\nsfx=%d\ngfx=%d\nui=%d\nfps=%d\n", LANG, sound_on ? 1 : 0, music_vol, sfx_vol, gfx, ui_size,
            show_fps ? 1 : 0);
    fclose(f);
}
static void loadSettings() {
    FILE* f = fopen(settingsPath().c_str(), "r");
    if (!f) return;
    char key[64];
    int v;
    while (fscanf(f, " %63[^=]=%d", key, &v) == 2) {
        string k = key;
        if (k == "lang" && CYR) LANG = (v == 1) ? 1 : 0;
        if (k == "sound") sound_on = v != 0;
        if (k == "music") music_vol = (int)clampf((float)v, 0, 10);
        if (k == "sfx") sfx_vol = (int)clampf((float)v, 0, 10);
        if (k == "gfx") gfx = (int)clampf((float)v, 0, 2);
        if (k == "ui") ui_size = (int)clampf((float)v, 0, 2);
        if (k == "fps") show_fps = v != 0;
    }
    fclose(f);
}

// ---------- прогресс: достижения и факт прохождения ----------
static const int ACH_N = 22;
static bool ach[ACH_N] = {false};
static bool beaten = false;  // игра пройдена: открыта секретная сложность
static int totalWood = 0, totalKills = 0;  // накопительно за всё время («Лесоруб», «Серийный убийца»)
static bool totalsDirty = false;
static vector<int> toastQ;   // очередь уведомлений о достижениях
static string progressPath() {
    string p = "forest_progress.txt";
    char* pref = SDL_GetPrefPath("forest", "game");
    if (pref) {
        p = string(pref) + "forest_progress.txt";
        SDL_free(pref);
    }
    return p;
}
static void saveProgress() {
    FILE* f = fopen(progressPath().c_str(), "w");
    if (!f) return;
    fprintf(f, "beaten=%d\n", beaten ? 1 : 0);
    fprintf(f, "twood=%d\n", totalWood);
    fprintf(f, "tkills=%d\n", totalKills);
    for (int i = 0; i < ACH_N; i++) fprintf(f, "a%d=%d\n", i, ach[i] ? 1 : 0);
    fclose(f);
    totalsDirty = false;
}
static void loadProgress() {
    FILE* f = fopen(progressPath().c_str(), "r");
    if (!f) return;
    char key[64];
    int v;
    while (fscanf(f, " %63[^=]=%d", key, &v) == 2) {
        string k = key;
        if (k == "beaten") beaten = v != 0;
        else if (k == "twood") totalWood = max(0, v);
        else if (k == "tkills") totalKills = max(0, v);
        else if (k.size() >= 2 && k[0] == 'a') {
            int id = atoi(k.c_str() + 1);
            if (id >= 0 && id < ACH_N) ach[id] = v != 0;
        }
    }
    fclose(f);
}
static void achUnlock(int id) {  // 0..13 по порядку списка достижений
    if (id < 0 || id >= ACH_N || ach[id]) return;
    if (diff == DF_SECRET && g.cheated) return;  // с читами достижения не выдаются
    ach[id] = true;
    toastQ.push_back(id);
    saveProgress();
}
// игра пройдена (любая концовка): секретный режим, «Одна жизнь», «Чемпион!» и сами концовки
static void onGameWon(int which) {
    achUnlock(which == 1 ? 0 : 1);
    beaten = true;
    achUnlock(10);
    if (diff == DF_CORE) achUnlock(11);
    if (g.play_t < 300.0f) achUnlock(12);
    saveProgress();
}
// накопительные счётчики: с читами не копятся
static void addWood(int n) {
    if (n <= 0 || (diff == DF_SECRET && g.cheated)) return;
    totalWood += n;
    totalsDirty = true;
    if (totalWood >= 500) achUnlock(19);  // Лесоруб
}
static void addKills(int n) {
    if (n <= 0 || (diff == DF_SECRET && g.cheated)) return;
    totalKills += n;
    totalsDirty = true;
    if (totalKills >= 250) achUnlock(20);  // Серийный убийца
}

// ---------- звук: всё создаётся кодом ----------
static const int SR = 22050;
struct Voice {
    const vector<int16_t>* d = nullptr;
    size_t pos = 0;
    float vol = 1;
    bool on = false;
};
static vector<int16_t> SFX[S_COUNT], TRK[4];
static Voice voices[24];
static const vector<int16_t>* musicData = nullptr;
static size_t musicPos = 0;
static float musicGain = 0, musicTarget = 0;
static SDL_AudioDeviceID adev = 0;
static bool SND_OK = false;
static int cur_track = -1;
// непрерывные звуки погоды: ветер и дождь крутятся по кругу, громкость плавно меняется
static vector<int16_t> WIND_LOOP, RAIN_LOOP;
static size_t windPos = 0, rainPos = 0;
static float windGain = 0, windTarget = 0, rainGain = 0, rainTarget = 0;

static void audioCb(void*, Uint8* stream, int len) {
    int16_t* out = (int16_t*)stream;
    int n = len / 2;
    for (int i = 0; i < n; i++) {
        float sum = 0;
        for (auto& v : voices) {
            if (!v.on) continue;
            sum += (*v.d)[v.pos] * v.vol;
            if (++v.pos >= v.d->size()) v.on = false;
        }
        if (musicData) {
            if (musicGain < musicTarget) musicGain = min(musicTarget, musicGain + 1.0f / (SR * 1.2f));
            else if (musicGain > musicTarget) musicGain = max(musicTarget, musicGain - 1.0f / (SR * 0.3f));
            sum += (*musicData)[musicPos] * musicGain;
            if (++musicPos >= musicData->size()) musicPos = 0;
        }
        if (windGain > 0.0001f || windTarget > 0.0001f) {
            float st = 1.0f / (SR * 1.5f);
            windGain += clampf(windTarget - windGain, -st, st);
            if (!WIND_LOOP.empty()) {
                sum += WIND_LOOP[windPos] * windGain;
                if (++windPos >= WIND_LOOP.size()) windPos = 0;
            }
        }
        if (rainGain > 0.0001f || rainTarget > 0.0001f) {
            float st = 1.0f / (SR * 1.5f);
            rainGain += clampf(rainTarget - rainGain, -st, st);
            if (!RAIN_LOOP.empty()) {
                sum += RAIN_LOOP[rainPos] * rainGain;
                if (++rainPos >= RAIN_LOOP.size()) rainPos = 0;
            }
        }
        out[i] = (int16_t)clampf(sum, -32767, 32767);
    }
}

typedef vector<float> Wav;
static Wav wNoise(float dur, float decay, float vol, float a) {
    Wav o;
    float prev = 0;
    for (int i = 0; i < (int)(SR * dur); i++) {
        prev += (rndf(-1, 1) - prev) * a;
        o.push_back(prev * expf(-decay * i / SR) * vol);
    }
    return o;
}
static Wav wTone(float freq, float dur, float decay, float vol, float sweep = 0) {
    Wav o;
    float ph = 0;
    for (int i = 0; i < (int)(SR * dur); i++) {
        float t = (float)i / SR;
        ph += 2 * 3.14159265f * (freq + sweep * t) / SR;
        o.push_back(sinf(ph) * expf(-decay * t) * vol);
    }
    return o;
}
static Wav wMix(initializer_list<Wav> l) {
    size_t n = 0;
    for (auto& w : l) n = max(n, w.size());
    Wav o(n, 0.0f);
    for (auto& w : l)
        for (size_t i = 0; i < w.size(); i++) o[i] += w[i];
    return o;
}
static Wav wCat(initializer_list<Wav> l) {
    Wav o;
    for (auto& w : l) o.insert(o.end(), w.begin(), w.end());
    return o;
}
static vector<int16_t> toPcm(const Wav& w, float vol) {
    vector<int16_t> o;
    o.reserve(w.size());
    for (float x : w) o.push_back((int16_t)(clampf(x, -1, 1) * 32767 * vol));
    return o;
}
static Wav makeTrack(int kind) {
    int msr = SR / 2, n = msr * 8;
    Wav out(n, 0.0f);
    auto note = [&](float freq, float start, float dur, float vol, float harm) {
        int s0 = (int)(start * msr), cnt = (int)(dur * msr);
        float w0 = 2 * 3.14159265f * freq / msr;
        for (int i = 0; i < cnt; i++) {
            int j = s0 + i;
            if (j >= n) break;
            float env = powf(sinf(3.14159265f * i / cnt), 1.5f);
            out[j] += (sinf(w0 * i) + harm * sinf(2 * w0 * i)) * env * vol;
        }
    };
    auto ping = [&](float start, float freq, float vol) {
        int s0 = (int)(start * msr);
        float w0 = 2 * 3.14159265f * freq / msr;
        for (int i = 0; i < (int)(0.45f * msr); i++) {
            int j = s0 + i;
            if (j >= n) break;
            out[j] += sinf(w0 * i) * expf(-9.0f * i / msr) * vol;
        }
    };
    if (kind == 0) {
        float ch[4][3] = {{220.0f, 261.63f, 329.63f}, {174.61f, 220.0f, 261.63f}, {261.63f, 329.63f, 392.0f}, {196.0f, 246.94f, 293.66f}};
        for (int k = 0; k < 4; k++)
            for (int i = 0; i < 3; i++) note(ch[k][i], 2.0f * k, 2.0f, 0.16f, 0.25f);
        note(659.25f, 0.4f, 1.4f, 0.06f, 0);
        note(523.25f, 2.6f, 1.4f, 0.06f, 0);
        note(587.33f, 4.4f, 1.4f, 0.06f, 0);
        note(440.0f, 6.2f, 1.6f, 0.06f, 0);
    } else if (kind == 1) {
        note(73.42f, 0, 8, 0.28f, 0.4f);
        note(110.0f, 0, 8, 0.18f, 0.3f);
        note(155.56f, 2.0f, 4.0f, 0.07f, 0.2f);
    } else {
        note(82.41f, 0, 8, 0.30f, 0.5f);
        note(116.54f, 0, 8, 0.14f, 0.3f);
        ping(1.1f, 1500, 0.10f);
        ping(3.3f, 1180, 0.09f);
        ping(5.0f, 1700, 0.08f);
        ping(6.6f, 1320, 0.10f);
    }
    Wav res;
    res.reserve(n * 2);
    for (int i = 0; i < n - 1; i++) {
        res.push_back(out[i]);
        res.push_back((out[i] + out[i + 1]) * 0.5f);
    }
    res.push_back(out[n - 1]);
    res.push_back(out[n - 1]);
    return res;
}
// эпичный трек для боя с боссом: барабаны, бас, медь, хор и героическая тема (всё создаётся кодом)
static Wav hiPass(Wav w) {
    for (size_t i = w.size(); i-- > 1;) w[i] = w[i] - 0.92f * w[i - 1];
    return w;
}
static Wav wSaw(float freq, float dur, float atk, float decay, float vol, int harm) {
    Wav o;
    for (int i = 0; i < (int)(SR * dur); i++) {
        float t = (float)i / SR, v = 0;
        for (int h = 1; h <= harm; h++) v += sinf(2 * 3.14159265f * freq * h * t) / h;
        o.push_back(v * (1 - expf(-t / atk)) * expf(-decay * t) * vol);
    }
    return o;
}
static Wav wPad(float freq, float dur, float vol) {
    Wav o;
    for (int i = 0; i < (int)(SR * dur); i++) {
        float t = (float)i / SR, f = freq * (1 + 0.004f * sinf(2 * 3.14159265f * 5 * t));
        float env = powf(sinf(3.14159265f * t / dur), 1.5f);
        o.push_back((sinf(2 * 3.14159265f * f * t) + 0.3f * sinf(4 * 3.14159265f * f * t)) * env * vol);
    }
    return o;
}
static Wav makeBossTrack() {
    const float beat = 0.5f;  // 120 ударов в минуту
    const int bars = 8;
    int n = (int)(SR * beat * 4 * bars);
    Wav out(n, 0.0f);
    auto addAt = [&](const Wav& w, float start) {
        int s0 = (int)(start * SR);
        for (size_t i = 0; i < w.size() && s0 + (int)i < n; i++) out[s0 + i] += w[i];
    };
    Wav timp = wMix({wTone(62, 0.45f, 7, 0.9f, -35), wNoise(0.12f, 40, 0.5f, 0.35f)});
    Wav snare = wMix({wNoise(0.22f, 16, 0.55f, 0.7f), wTone(190, 0.15f, 22, 0.35f, -120)});
    Wav hat = hiPass(wNoise(0.05f, 60, 0.4f, 1.0f));
    for (auto& v : hat) v *= 0.4f;
    Wav crash = hiPass(wNoise(1.4f, 2.8f, 0.5f, 1.0f));
    const float roots[4] = {73.42f, 58.27f, 65.41f, 55.0f};
    const float chords[4][3] = {{146.83f, 174.61f, 220.0f}, {116.54f, 146.83f, 174.61f}, {130.81f, 164.81f, 196.0f}, {110.0f, 138.59f, 164.81f}};
    const int bassPat[8] = {0, 0, 12, 0, 0, 0, 12, 7};
    const float lead[4][4] = {{587.33f, 698.46f, 880.0f, 698.46f}, {698.46f, 587.33f, 466.16f, 587.33f}, {783.99f, 659.25f, 523.25f, 659.25f}, {554.37f, 659.25f, 880.0f, 987.77f}};
    for (int b = 0; b < bars; b++) {
        float T0 = b * 4 * beat;
        int c = b % 4;
        addAt(timp, T0);
        addAt(timp, T0 + 2 * beat);
        if (b % 2 == 1) addAt(timp, T0 + 3.5f * beat);
        addAt(snare, T0 + beat);
        addAt(snare, T0 + 3 * beat);
        for (int k = 0; k < 8; k++) addAt(hat, T0 + k * 0.25f);
        if (b == 0 || b == 4) addAt(crash, T0);
        for (int k = 0; k < 8; k++) addAt(wSaw(roots[c] * powf(2.0f, bassPat[k] / 12.0f), 0.24f, 0.005f, 5, 0.30f, 4), T0 + k * 0.25f);
        for (int i = 0; i < 3; i++) {
            addAt(wSaw(chords[c][i], 1.95f, 0.06f, 0.6f, 0.10f, 5), T0);
            addAt(wSaw(chords[c][i], 0.4f, 0.02f, 4, 0.08f, 5), T0 + 2 * beat);
            addAt(wPad(chords[c][i] * 2, 2.0f, 0.05f), T0);
        }
        if (b >= 4)
            for (int k = 0; k < 4; k++) addAt(wSaw(lead[b - 4][k], 0.45f, 0.03f, 1.2f, 0.13f, 5), T0 + k * beat);
    }
    float peak = 0;
    for (float v : out) peak = max(peak, fabsf(v));
    if (peak > 0.9f)
        for (auto& v : out) v *= 0.9f / peak;
    return out;
}

// жуткий далёкий вой: подъём и спад тона с дрожанием, дыхание и «приглушение» расстоянием
static Wav wWail(float dur, float f0, float f1, float vib, float vol) {
    Wav o;
    float ph = 0, lp = 0;
    int n = (int)(SR * dur);
    for (int i = 0; i < n; i++) {
        float t = (float)i / SR, u = t / dur;
        float f = f0 + (f1 - f0) * sinf(3.14159265f * u) + vib * sinf(2 * 3.14159265f * 7 * t);
        ph += 2 * 3.14159265f * f / SR;
        float env = min(1.0f, u * 10) * min(1.0f, (1 - u) * 4);
        float s = sinf(ph) + 0.5f * sinf(2 * ph + 0.7f) + 0.3f * sinf(3 * ph) + 0.25f * rndf(-1, 1);
        lp += (s - lp) * 0.3f;
        o.push_back(lp * env * vol * 0.5f);
    }
    return o;
}
static Wav cricketChirp(float f, int pulses) {  // сверчок: короткая трель из импульсов
    Wav o, gp((int)(SR * 0.035f), 0.0f);
    for (int i = 0; i < pulses; i++) {
        Wav pl = wTone(f + i * 25, 0.03f, 30, 0.55f, 160);
        o.insert(o.end(), pl.begin(), pl.end());
        o.insert(o.end(), gp.begin(), gp.end());
    }
    return o;
}

// приятный победный звук достижения: быстрое арпеджио и светлый аккорд
static Wav achChime() {
    Wav o;
    const float nt[4] = {523.25f, 659.25f, 783.99f, 1046.5f};
    for (float f : nt) {
        Wav a = wMix({wTone(f, 0.17f, 9, 0.5f), wTone(f * 2, 0.17f, 12, 0.12f)});
        o.insert(o.end(), a.begin(), a.end());
    }
    Wav c = wMix({wTone(1046.5f, 0.8f, 3.5f, 0.38f), wTone(1318.5f, 0.8f, 3.5f, 0.3f), wTone(1568.0f, 0.8f, 3.5f, 0.26f), wTone(2093.0f, 0.8f, 6, 0.1f)});
    o.insert(o.end(), c.begin(), c.end());
    return o;
}

// шов зацикленного звука: хвост плавно переходит в начало
static Wav loopify(const Wav& w, int fade) {
    int n = (int)w.size() - fade;
    Wav o(n);
    for (int i = 0; i < n; i++) {
        if (i < fade) {
            float k = (float)i / fade;
            o[i] = w[i] * k + w[n + i] * (1 - k);
        } else o[i] = w[i];
    }
    return o;
}
static void normalizeWav(Wav& w, float peakTo) {
    float peak = 0;
    for (float v : w) peak = max(peak, fabsf(v));
    if (peak > 0.0001f)
        for (auto& v : w) v *= peakTo / peak;
}
// ветер: низкочастотный шум с порывами и тихим подвыванием
static Wav makeWind() {
    const float D = 6.0f, PI2 = 6.2831853f;
    int fade = SR / 2, n = (int)(SR * D) + fade;
    Wav o(n);
    float a = 0, b = 0, ph = 0;
    for (int i = 0; i < n; i++) {
        float t = (float)i / SR;
        float gust = 0.55f + 0.30f * sinf(PI2 * t / D * 2) + 0.15f * sinf(PI2 * t / D * 5 + 1.3f);
        a += (rndf(-1, 1) - a) * (0.03f + 0.05f * gust);
        b += (a - b) * 0.25f;
        ph += PI2 * (420 + 90 * sinf(PI2 * t / D * 3)) / SR;
        o[i] = b * 5.0f * gust + 0.05f * sinf(ph) * gust * gust;
    }
    normalizeWav(o, 0.85f);
    return loopify(o, fade);
}
// дождь: шипение множества капель и редкие частые «тики»
static Wav makeRain() {
    int fade = SR / 4, n = SR * 3 + fade;
    Wav o(n, 0.0f);
    float lp = 0, lo = 0;
    for (int i = 0; i < n; i++) {
        lp += (rndf(-1, 1) - lp) * 0.55f;
        lo += (lp - lo) * 0.06f;
        o[i] = (lp - lo) * (0.55f + 0.45f * rndf(0, 1));
    }
    int tick = (int)(SR * 0.015f);
    for (int i = 0; i < n; i++)
        if (chance(0.0009f)) {
            float f = rndf(2000, 4500), amp = rndf(0.3f, 0.8f);
            for (int j = 0; j < tick && i + j < n; j++) o[i + j] += sinf(6.2831853f * f * j / SR) * expf(-j / (SR * 0.004f)) * amp;
        }
    normalizeWav(o, 0.8f);
    return loopify(o, fade);
}
// гром: глухой раскат; во втором варианте сначала резкий треск
static Wav makeThunder(bool crack) {
    int n = (int)(SR * (crack ? 3.4f : 4.8f));
    Wav o(n);
    float lp = 0, lp2 = 0, ph = 0;
    for (int i = 0; i < n; i++) {
        float t = (float)i / SR;
        lp += (rndf(-1, 1) - lp) * 0.05f;
        lp2 += (lp - lp2) * 0.08f;
        float roll = 0.65f + 0.35f * sinf(6.2831853f * (1.3f + 0.5f * (crack ? 1 : 0)) * t + sinf(5 * t));
        float env = (1 - expf(-t / 0.05f)) * expf(-(crack ? 1.0f : 0.7f) * t);
        ph += 6.2831853f * (58 - 9 * t) / SR;
        o[i] = (lp2 * 12.0f + 0.35f * sinf(ph)) * env * roll;
    }
    if (crack) {
        Wav c = hiPass(wNoise(0.3f, 12, 1.0f, 0.8f));
        for (size_t i = 0; i < c.size() && i < o.size(); i++) o[i] += c[i] * 0.9f;
    }
    int fo = (int)(SR * 0.4f);  // плавное затихание в конце, чтобы не было щелчка
    for (int i = 0; i < fo && i < n; i++) o[n - 1 - i] *= (float)i / fo;
    normalizeWav(o, 0.9f);
    return o;
}

static void buildAudio() {
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = SR;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    want.callback = audioCb;
    adev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (!adev) return;
    float sv = 0.6f;
    SFX[S_GUN] = toPcm(wMix({wNoise(0.22f, 18, 0.9f, 0.6f), wTone(140, 0.22f, 20, 0.7f, -300)}), sv);
    SFX[S_ARROW] = toPcm(wMix({wTone(420, 0.16f, 22, 0.6f, -1500), wNoise(0.1f, 30, 0.3f, 0.3f)}), sv);
    SFX[S_SWING] = toPcm(wNoise(0.16f, 9, 0.5f, 0.25f), sv);
    SFX[S_HIT] = toPcm(wMix({wTone(160, 0.12f, 28, 0.9f, -400), wNoise(0.1f, 30, 0.5f, 0.4f)}), sv);
    SFX[S_THROW] = toPcm(wNoise(0.25f, 6, 0.45f, 0.12f), sv);
    SFX[S_BOOM] = toPcm(wMix({wNoise(0.7f, 5, 0.9f, 0.2f), wTone(70, 0.7f, 6, 0.8f, -30)}), sv);
    SFX[S_PICKUP] = toPcm(wCat({wTone(660, 0.07f, 10, 0.6f), wTone(880, 0.1f, 12, 0.6f)}), sv);
    SFX[S_CHEST] = toPcm(wCat({wTone(523, 0.1f, 8, 0.6f), wTone(659, 0.1f, 8, 0.6f), wTone(784, 0.22f, 7, 0.6f)}), sv);
    SFX[S_ARMOR] = toPcm(wMix({wTone(900, 0.2f, 15, 0.5f), wTone(1350, 0.2f, 15, 0.4f), wNoise(0.08f, 40, 0.3f, 0.6f)}), sv);
    SFX[S_HURT] = toPcm(wMix({wTone(110, 0.2f, 12, 0.8f, -150), wNoise(0.2f, 15, 0.4f, 0.3f)}), sv);
    SFX[S_DIE] = toPcm(wTone(300, 0.7f, 3, 0.7f, -400), sv);
    SFX[S_CLICK] = toPcm(wTone(1000, 0.04f, 60, 0.5f), sv);
    SFX[S_CRICKET] = toPcm(cricketChirp(4300, 4), sv);
    SFX[S_CRICKET2] = toPcm(cricketChirp(3700, 3), sv);
    SFX[S_SCREAM] = toPcm(wWail(1.5f, 520, 380, 40, 0.8f), sv);
    SFX[S_SCREAM2] = toPcm(wWail(1.1f, 760, 520, 60, 0.8f), sv);
    SFX[S_ACH] = toPcm(achChime(), sv);
    WIND_LOOP = toPcm(makeWind(), 0.8f);
    RAIN_LOOP = toPcm(makeRain(), 0.7f);
    SFX[S_THUNDER] = toPcm(makeThunder(false), 0.9f);
    SFX[S_THUNDER2] = toPcm(makeThunder(true), 0.9f);
    {  // хруст льда под ногами: несколько коротких сухих щелчков и глухой низкий треск
        auto gap = [](float d) { return wTone(0, d, 0, 0); };
        SFX[S_CRACK] = toPcm(wMix({wCat({wNoise(0.035f, 90, 0.9f, 0.85f), gap(0.025f), wNoise(0.05f, 60, 0.7f, 0.8f), gap(0.02f), wNoise(0.08f, 40, 0.55f, 0.6f)}),
                                   wTone(170, 0.16f, 24, 0.35f, -260)}), sv);
        SFX[S_CRACK2] = toPcm(wMix({wCat({wNoise(0.03f, 110, 0.8f, 0.9f), gap(0.035f), wNoise(0.04f, 80, 0.75f, 0.85f), gap(0.015f), wNoise(0.06f, 50, 0.5f, 0.7f), gap(0.02f), wNoise(0.05f, 60, 0.4f, 0.8f)}),
                                    wTone(230, 0.12f, 30, 0.3f, -340), wTone(2400, 0.05f, 90, 0.2f, -5000)}), sv);
    }
    for (int i = 0; i < 3; i++) TRK[i] = toPcm(makeTrack(i), 0.55f);
    TRK[3] = toPcm(makeBossTrack(), 0.55f);
    SDL_PauseAudioDevice(adev, 0);
    SND_OK = true;
}

static void playVol(int id, float k) {
    if (!SND_OK || !sound_on || id < 0 || id >= S_COUNT || SFX[id].empty()) return;
    SDL_LockAudioDevice(adev);
    for (auto& v : voices)
        if (!v.on) {
            v.d = &SFX[id];
            v.pos = 0;
            v.vol = sfx_vol / 10.0f * k;
            v.on = true;
            break;
        }
    SDL_UnlockAudioDevice(adev);
}
static void play(int id) { playVol(id, 1.0f); }
// ночью: фоновый стрекот сверчков и далёкие крики аборигенов в случайные моменты
static void updateNightSounds(float dt) {
    static float ct = 0, st = 15;
    float dk = darkK();
    if (g.mode != -1 || dk < 0.5f || !onLand(g.p)) return;
    ct -= dt;
    if (ct <= 0) {
        ct = rndf(0.25f, 0.8f);
        playVol(chance(0.5f) ? S_CRICKET : S_CRICKET2, 0.2f + 0.15f * dk);
    }
    st -= dt;
    if (st <= 0) {
        st = rndf(14, 34);
        playVol(chance(0.5f) ? S_SCREAM : S_SCREAM2, rndf(0.25f, 0.45f));
    }
}
// смена погоды: ждём случайное время, затем ветер, дождь или гроза; плавные нарастание и затухание
// сила метели: ветер в зимнем биоме
static float blizzardK() { return g.wx.snow * clampf((g.wx.wind - 0.3f) / 0.4f, 0.0f, 1.0f); }
static void updateWeather(float dt) {
    Weather& w = g.wx;
    bool out = g.mode == -1;  // время погоды идёт только на поверхности, как и смена дня
    if (out) {
        if (w.wait < 0) w.wait = rndf(40, 100);
        if (w.kind == 0) {
            w.wait -= dt;
            if (w.wait <= 0) {
                float r = rndf(0, 1);
                w.kind = r < 0.35f ? 1 : (r < 0.75f ? 2 : 3);
                w.left = w.kind == 3 ? rndf(40, 70) : rndf(35, 85);
                w.nextBolt = rndf(3, 6);
            }
        } else {
            w.left -= dt;
            if (w.left <= 0) {
                w.kind = 0;
                w.wait = rndf(50, 140);
            }
        }
    }
    float tw = out && w.kind >= 1 ? (w.kind == 3 ? 1.0f : (w.kind == 1 ? 0.7f : 0.35f)) : 0.0f;
    float tr = out && w.kind >= 2 ? (w.kind == 3 ? 1.0f : 0.55f) : 0.0f;
    float ts = out && w.kind == 3 ? 1.0f : 0.0f;
    auto approach = [&](float& v, float t) { v += clampf(t - v, -0.25f * dt, 0.25f * dt); };
    approach(w.wind, tw);
    approach(w.rain, tr);
    approach(w.storm, ts);
    float tsn = out && inSnowBiome(g.p) ? 1.0f : 0.0f;  // при входе в зимний биом снег включается плавно, при выходе так же исчезает
    w.snow += clampf(tsn - w.snow, -0.5f * dt, 0.5f * dt);
    if (w.storm > 0.6f) {  // молнии: вспышка, двойной блеск, разряд и гром с задержкой
        w.nextBolt -= dt;
        if (w.nextBolt <= 0) {
            w.nextBolt = rndf(4, 11);
            w.flash = 1.0f;
            w.flash2 = 0.11f;
            w.bolt = 0.28f;
            w.boltX = rndf(0.15f, 0.85f);
            w.boltY = rndf(0.4f, 0.8f);
            w.seed = (unsigned)rnd(1, 1000000);
            w.thunderIn = rndf(0.2f, 2.6f);
            w.thunderVol = 1.0f - 0.55f * w.thunderIn / 2.6f;
            w.thunderKind = chance(0.5f) ? 1 : 0;
        }
    }
    w.flash = max(0.0f, w.flash - dt * 2.8f);
    w.bolt = max(0.0f, w.bolt - dt);
    if (w.flash2 > 0) {
        w.flash2 -= dt;
        if (w.flash2 <= 0) {
            w.flash = max(w.flash, 0.75f);
            w.flash2 = -1;
        }
    }
    if (w.thunderIn >= 0) {
        w.thunderIn -= dt;
        if (w.thunderIn < 0) {
            playVol(w.thunderKind ? S_THUNDER2 : S_THUNDER, w.thunderVol);
            w.thunderIn = -1;
        }
    }
}
static void applyVolumes() {
    if (!SND_OK) return;
    SDL_LockAudioDevice(adev);
    musicTarget = (sound_on && cur_track >= 0) ? 0.5f * music_vol / 10.0f : 0.0f;
    SDL_UnlockAudioDevice(adev);
}
static void applyWeatherSound() {  // громкость ветра и дождя; в паузе и меню стихают
    if (!SND_OK) return;
    bool on = sound_on && state == 1 && g.mode == -1;
    float k = sfx_vol / 10.0f;
    SDL_LockAudioDevice(adev);
    windTarget = on ? 0.6f * g.wx.wind * (1.0f + 0.5f * blizzardK()) * k : 0.0f;  // метель воет сильнее
    rainTarget = on ? 0.55f * g.wx.rain * (1.0f - 0.9f * g.wx.snow) * k : 0.0f;    // снег почти беззвучен
    SDL_UnlockAudioDevice(adev);
}
static int wantTrack() {
    if (state != 1) return 0;
    if (g.mode == 5 && g.p.y < 600 && !g.boss_dead) return 3;
    if (g.mode == -1) return (fmodf(g.day, 60.0f) > 30 && onLand(g.p)) ? 1 : 0;
    if (g.mode == 6) return 0;
    return 2;
}
static void updateMusic() {
    if (!SND_OK) return;
    int wt = wantTrack();
    if (wt != cur_track) {
        SDL_LockAudioDevice(adev);
        musicData = &TRK[wt];
        musicPos = 0;
        musicGain = 0;
        SDL_UnlockAudioDevice(adev);
        cur_track = wt;
    }
    applyVolumes();
    applyWeatherSound();
}

// ---------- раскладка кнопок ----------
static int S = 135, JR = 175, PCx = 0, PCy = 0, PR = 56;
static V PAD;
struct Btn {
    V c;
    float r;
};
enum { B_ATK = 0, B_SW, B_MO, B_COUNT, B_NONE = -1 };
static Btn BTN[3];
static Rc RECT_PLANE, RECT_TIMMY;
static const float UI_SCALE[3] = {0.8f, 1.0f, 1.25f};
static void applyLayout() {
    S = (int)(min(W, H) / 8 * UI_SCALE[ui_size]);
    JR = (int)(S * 1.3f);
    PAD = V(2.2f * S, H - 2.2f * S);
    BTN[B_ATK] = {V(W - 1.8f * S, H - 2.0f * S), 1.0f * S};
    BTN[B_SW] = {V(W - 1.8f * S, H - 4.2f * S), 0.7f * S};
    BTN[B_MO] = {V(W - 4.0f * S, H - 1.4f * S), 0.8f * S};
    PCx = W - (int)(S * 0.7f);
    PCy = (int)(S * 0.7f);
    PR = (int)(S * 0.42f);
    int bw = (int)(W * 0.42f), bh = (int)(H * 0.12f);
    RECT_PLANE = {(int)(W * 0.05f), (int)(H * 0.30f), bw, bh};
    RECT_TIMMY = {(int)(W * 0.53f), (int)(H * 0.30f), bw, bh};
}
static int uiHit(V q) {
    for (int i = 0; i < 3; i++)
        if (vdist(q, BTN[i].c) < BTN[i].r) return i;
    return B_NONE;
}
static V invBtn() { return V(PCx - 2.4f * PR, (float)PCy); }  // кнопка инвентаря (рядом с паузой)
static Rc cheatBtnRect() {  // фиолетовая кнопка «ЧИТЫ» (только на Секретной сложности)
    int w = max(150, textW(fnorm, T("cheat_btn")) + 36), h = fnorm.h + 14;
    return {W - 14 - w, PCy + PR + fnorm.h + 26, w, h};
}
static V lighterBtn() { return V(PCx - 4.8f * PR, (float)PCy); }  // кнопка зажигалки
static V flashBtn() { return V(PCx - 7.2f * PR, (float)PCy); }    // кнопка фонарика (когда найден)


// ---------- урон и списки ----------
static void hurt(float x) {
    if (x <= 0) return;
    if (godOn()) return;  // режим Бога
    x *= diffMul();  // на сложной и хардкоре враги бьют в 2 раза сильнее
    if (g.armor > 0) {
        float take = min(g.armor, x);
        g.armor -= take;
        x -= take;
    }
    g.hp -= x;
    if (g.hurt_cd <= 0) {
        g.hurt_cd = 0.45f;
        play(S_HURT);
    }
}
static vector<Ent*> curEn() {
    vector<Ent*> r;
    if (g.mode == -1) {
        for (auto& e : g.en) r.push_back(&e);
        for (auto& e : g.vil) r.push_back(&e);
    } else {
        for (auto& e : g.caves[g.mode].en) r.push_back(&e);
    }
    return r;
}
static vector<Ent*> targets() {
    vector<Ent*> r = curEn();
    if (g.mode == -1)
        for (auto& e : g.an) r.push_back(&e);
    return r;
}
static bool hasWeapon(int w) { return find(g.owned.begin(), g.owned.end(), w) != g.owned.end(); }
static int& ammoRef(int am) { return am == 1 ? g.arrows : (am == 2 ? g.bullets : (am == 3 ? g.acorns : g.flares)); }

// ---------- проходимость пещер ----------
static bool inRects(V q, const vector<Rc>& rs) {
    for (auto& r : rs)
        if (inRc(q.x, q.y, r)) return true;
    return false;
}
static int zoneAt(V q) { return zoneIn(g.mode, q); }
static bool walkOk(V q, const char** why) {
    if (why) *why = nullptr;
    int z = zoneAt(q);
    if (z == Z_FLOOR) return true;
    if (z == Z_CLIFF) {
        if (g.climb) return true;
        if (why) *why = "climb";
        return false;
    }
    if (z == Z_WATER) {
        if (g.scuba) return true;
        if (why) *why = "scuba";
        return false;
    }
    if (z == Z_GATE) {
        if (g.caves[g.mode].gate) return true;
        if (why) *why = "gate";
        return false;
    }
    if (z == Z_DOOR) {
        Cave& cv = g.caves[g.mode];
        for (auto& d : GEO[g.mode].doors) {
            Rc wide = {d.r.x - CS, d.r.y - CS, d.r.w + 2 * CS, d.r.h + 2 * CS};  // клетки сетки выступают за дверь: у проёма не должно быть невидимой стены
            if (inRc(q.x, q.y, wide)) {
                if (doorFlag(cv, d.name)) return true;
                if (why) *why = d.gold ? "gold" : "card";
                return false;
            }
        }
    }
    return false;
}
static bool baseOk(V q) {  // обзорная площадка Базы: парапет, скальные стены и пьедестал не пускают
    if (q.x < 74 || q.x > 1526 || q.y < 624 || q.y > 1000) return false;
    return vdist(q, CONSOLE_P) >= 40;
}
static V stepBase(V old, V delta) {
    V nw = old + delta;
    if (baseOk(nw)) return nw;
    V nx(nw.x, old.y), ny(old.x, nw.y);
    if (baseOk(nx)) return nx;
    if (baseOk(ny)) return ny;
    return old;
}
static V stepPlayer(V old, V delta) {
    V nw = old + delta;
    const char* why = nullptr;
    if (walkOk(nw, &why)) return nw;
    V nx(nw.x, old.y), ny(old.x, nw.y), res;
    if (walkOk(nx, nullptr)) res = nx;
    else if (walkOk(ny, nullptr)) res = ny;
    else res = old;
    if (why && g.blk <= 0 && vlen(delta) > 0) {
        g.blk = 2.5f;
        say(T((string("need_") + why).c_str()));
    }
    return res;
}
static bool enemyOk(V q) {
    int m = g.mode;
    if (m < 0) return vdist(q, CRATER_P) >= CRATER_R;  // воронка непроходима
    if (!GEO[m].has) return true;
    int z = zoneIn(m, q);
    return z == Z_FLOOR || (z == Z_GATE && g.caves[m].gate);
}
static V emove(V pos, V delta) {
    V nw = pos + delta;
    if (enemyOk(nw)) return nw;
    V nx(nw.x, pos.y), ny(pos.x, nw.y);
    if (enemyOk(nx)) return nx;
    if (enemyOk(ny)) return ny;
    return pos;
}

// ---------- враги ----------
// прогулка вокруг точки: жители у хижин и ночные враги у костра «живут своей жизнью», даже когда не видят игрока
static void patrolAround(Ent& en, V c, float rmin, float rmax, float runSpeed, float dt) {
    en.wt -= dt;
    if (en.wt <= 0) {
        en.wt = rndf(1, 3);
        en.wd = chance(0.7f) ? vrot(V(1, 0), (float)rnd(0, 359)) : V(0, 0);
    }
    float d = vdist(en.p, c);
    V step;
    if (d > rmax) step = toward(en.p, c, runSpeed) * dt;
    else if (d < rmin) step = -toward(en.p, c, runSpeed * 0.7f) * dt;
    else step = en.wd * (32 * dt);
    en.p = emove(en.p, step);
}
// параметры ближней атаки: дистанция начала замаха и поражения, время замаха и паузы, урон за удар
struct AtkSpec {
    float reach, hitR, wind, recov, dmg;
};
static AtkSpec atkSpec(const Ent& en) {
    float dm = dayMul(en.kind);
    switch (en.kind) {
        case K_MUTANT: return {52, 68, 0.40f, 0.6f, 35.0f * dm};
        case K_MINI: return {72, 96, 0.55f, 0.9f, 68.0f * dm};
        case K_LARVA: return {30, 42, 0.20f, 0.45f, 13.0f * dm};
        default: return {44, 60, 0.34f, 0.55f, (en.night ? 34.0f : 24.0f) * dm};
    }
}
static void updateEn(vector<Ent>& lst, V p, float dt, float aggro, bool fireOn) {
    bool landOk = onLand(p), invis = invisOn();
    vector<Ent> add;  // новые личинки
    int larvae = 0;
    for (auto& e : lst)
        if (e.kind == K_LARVA) larvae++;
    for (auto& en : lst) {
        if (en.kind == K_BOSS) continue;
        if (en.swing > 0) en.swing -= dt;
        if (en.atk_cd > 0) en.atk_cd -= dt;
        if (en.dash_cd > 0) en.dash_cd -= dt;
        if (en.spawn_cd > 0) en.spawn_cd -= dt;
        float d = vdist(en.p, p);
        AtkSpec sp = atkSpec(en);
        if (en.atk > 0) {  // замах: стоит на месте, следит за игроком, в конце бьёт
            en.atk -= dt;
            if (en.atk > sp.wind * 0.3f && d > 0) en.atk_dir = vnorm(p - en.p);
            if (en.atk <= 0) {
                en.swing = 0.22f;
                en.atk_cd = sp.recov;
                if (!invis && vdist(en.p, p) < sp.hitR) hurt(sp.dmg);  // бьёт, только если игрок ещё рядом
                play(S_SWING);
            }
            continue;
        }
        if (en.kind == K_MINI) {  // мини-босс: таран и выпуск личинок
            if (en.dash > 0) {
                en.dash -= dt;
                en.p = emove(en.p, en.atk_dir * (430 * dt));
                if (!en.atk_hit && !invis && vdist(en.p, p) < 46) {  // таран задевает игрока один раз и отбрасывает
                    en.atk_hit = true;
                    hurt(50.0f * dayMul(en.kind));
                    g.p = emove(g.p, en.atk_dir * 50);
                }
                if (en.dash <= 0) en.atk_cd = max(en.atk_cd, 0.8f);
                continue;
            }
            if (en.tele > 0) {  // присел и целится
                en.tele -= dt;
                if (en.tele <= 0) {
                    en.dash = en.atk_w;  // длительность рывка подобрана под расстояние до цели
                    en.atk_hit = false;
                }
                continue;
            }
            if (en.spawn_t > 0) {
                en.spawn_t -= dt;
                if (en.spawn_t <= 0) {
                    int lvl = max(0, min(3, (int)lroundf((en.mx / max(0.1f, en.sm) - 140.0f) / 30.0f)));
                    for (int k = 0; k < 3; k++) {
                        Ent l = mkLarva(en.p + vrot(V(30, 0), (float)(k * 120 + rnd(0, 60))), lvl);
                        rescaleEnt(l);
                        add.push_back(l);
                        larvae++;
                        for (int j = 0; j < 3 && g.fx.size() < 150; j++) {  // зелёная слизь при вылуплении
                            Fx x;
                            x.p = l.p;
                            x.v = vrot(V(rndf(20, 60), 0), (float)rnd(0, 359));
                            x.life = rndf(0.4f, 0.7f);
                            x.size = 5;
                            x.var = 2;
                            g.fx.push_back(x);
                        }
                    }
                    play(S_THROW);
                }
                continue;
            }
        }
        bool mut = en.kind == K_MUTANT || en.kind == K_MINI || en.kind == K_LARVA;
        float sm = stealthMul();  // скрытная броня: враги замечают игрока хуже
        bool sees = !invis && !(mut && d > aggro * sm) && !(!mut && g.stealth > 0 && d > 900 * sm) && !(!mut && g.mode == -1 && !landOk);
        if (!sees) {
            if (en.hasHome) patrolAround(en, en.home, 0, 130, 50, dt);  // жители у хижин гуляют по своей территории, даже при невидимости
            else if (g.mode == -1) {  // ночные враги без цели идут к горящему костру и патрулируют вокруг него
                if (fireOn && g.fire > 0) {
                    if (vdist(en.p, FIRE_P) > 430) en.p = emove(en.p, toward(en.p, FIRE_P, en.night ? 108.0f : 90.0f) * dt);
                    else patrolAround(en, FIRE_P, 190, 330, 70, dt);
                } else patrolAround(en, en.p, 0, 1e9f, 0, dt);  // костра нет: бродят на месте
            }
            continue;
        }
        if (en.hasHome && d > 320) {
            patrolAround(en, en.home, 0, 130, 50, dt);
            continue;
        }
        if (en.kind == K_MINI) {  // решает, что делать: таран издалека, личинки или обычная драка
            if (en.dash_cd <= 0 && d > 150 && d < 460) {
                en.tele = 0.55f;
                en.dash_cd = 6.5f;
                en.atk_dir = vnorm(p - en.p);
                en.atk_w = max(0.35f, min(1.1f, (d + 70.0f) / 430.0f));
                continue;
            }
            if (en.spawn_cd <= 0 && d < 520 && larvae < 8) {
                en.spawn_t = 0.75f;
                en.spawn_cd = 10.0f;
                continue;
            }
        }
        if (d < sp.reach && en.atk_cd <= 0) {  // близко: замах
            en.atk = sp.wind;
            en.atk_w = sp.wind;
            en.atk_dir = vnorm(p - en.p);
            en.atk_hit = false;
            continue;
        }
        float spd = en.kind == K_MUTANT ? 95.0f : (en.kind == K_MINI ? 80.0f : (en.kind == K_LARVA ? 115.0f : (en.night ? 108.0f : 90.0f)));
        if (en.kind == K_LARVA && d > 0) en.dir = vnorm(p - en.p);
        if (fireOn && g.fire > 0 && vdist(en.p, FIRE_P) < 150) en.p = emove(en.p, -toward(en.p, FIRE_P, spd) * dt);
        else if (d > sp.reach * 0.8f) en.p = emove(en.p, toward(en.p, p, spd) * dt);  // вплотную не лезут
    }
    for (auto& e : add) lst.push_back(e);
}
// ночные враги на поверхности: аборигены каждую ночь, с 4-го дня мутанты, с 6-го ещё и 1 крупный
static void spawnNight(V p, bool isNight) {
    if (diff == DF_PEACE) {
        g.en.clear();
        return;
    }
    int dn = dayNum();
    if (dn != g.scaled_day) {
        g.scaled_day = dn;
        rescaleAll();
    }
    if (!isNight) {  // днём уходят не все: «задержавшиеся» остаются на острове
        for (int i = (int)g.en.size() - 1; i >= 0; i--)
            if (!g.en[i].stay || vdist(g.en[i].p, p) > 2200) {
                if (chance(0.05f)) g.en.erase(g.en.begin() + i);
                break;
            }
        return;
    }
    if (!onLand(p)) return;
    int nat = 0, mut = 0, stayN = 0;
    for (auto& e : g.en) {
        if (e.kind == K_NATIVE) nat++;
        else if (e.kind == K_MUTANT) mut++;
        if (e.stay) stayN++;
    }
    auto place = [&]() {
        V q = p + vrot(V(600, 0), (float)rnd(0, 359));
        for (int k = 0; k < 60 && coastE(q) < BEACH; k++) q = q + (ISLE_C - q) * 0.05f;  // не на воде
        return q;
    };
    if (nat < 4 && chance(0.006f)) {
        Ent nn = mk(place(), K_NATIVE);
        nn.night = true;
        nn.hp = nn.mx = 55;
        nn.stay = stayN < 6 && chance(0.35f);
        rescaleEnt(nn);
        g.en.push_back(nn);
    }
    if (dn >= 4 && mut < min(3 + dn - 4, 8) && chance(0.006f)) {
        Ent nm = mk(place(), K_MUTANT, 0);
        nm.stay = stayN < 6 && chance(0.35f);
        rescaleEnt(nm);
        g.en.push_back(nm);
    }
    if (dn >= 6 && g.mini_day != dn) {  // с 6-го дня за ночь приходит 1 крупный мутант
        g.mini_day = dn;
        Ent nb = mkmini(place(), 0);
        nb.stay = stayN < 6 && chance(0.35f);
        rescaleEnt(nb);
        g.en.push_back(nb);
    }
}
static void spawnMinions(vector<Ent>& add, const Ent& b) {
    for (int i = 0; i < 3; i++) {
        V q = b.p + vrot(V(90, 0), (float)rnd(0, 359));
        q.x = clampf(q.x, 440, 1560);
        q.y = clampf(q.y, 100, 520);
        Ent m = mk(q, K_MUTANT, 1);
        rescaleEnt(m);
        add.push_back(m);
    }
}
// ударная волна босса: кольцо расходится от центра, урон получает тот, кто в радиусе
static void bossShock(Ent& b, V center, V p, float radius, float dmg) {
    b.wave = 0;
    b.waveR = radius;
    b.waveP = center;
    if (vdist(p, center) < radius) hurt(dmg);
    play(S_BOOM);
}
static void updateBoss(vector<Ent>& lst, size_t bi, V p, float dt) {
    if (invisOn()) return;
    Ent b = lst[bi];
    vector<Ent> add;
    bool ph2 = b.hp < b.mx * 0.5f;
    V bp = b.p;
    if (b.flash > 0) b.flash -= dt;
    if (b.swing > 0) b.swing -= dt;
    if (b.atk_cd > 0) b.atk_cd -= dt;
    if (b.wave >= 0) {
        b.wave += dt;
        if (b.wave > 0.55f) b.wave = -1;
    }
    if (b.stun > 0) {
        b.stun -= dt;
    } else if (b.atk > 0) {  // кулачный удар: замах, затем удар с ударной волной перед боссом
        b.atk -= dt;
        if (b.atk > 0.25f && vdist(p, bp) > 0) b.atk_dir = vnorm(p - bp);
        if (b.atk <= 0) {
            b.swing = 0.28f;
            b.atk_cd = ph2 ? 1.8f : 2.4f;
            b.p = bp;
            bossShock(b, bp + b.atk_dir * 85, p, 135, 45);
        }
    } else if (b.slam > 0) {  // прыжок-топот: долгий замах, огромная ударная волна
        b.slam -= dt;
        if (b.slam <= 0) {
            b.p = bp;
            bossShock(b, bp, p, 190, 40);
            b.stun = 0.7f;
            b.flash = 0.3f;
        }
    } else if (b.tele > 0) {  // подготовка к рывку: замирает и целится
        b.tele -= dt;
        if (b.tele <= 0) b.ch = 0.7f;
    } else if (b.ch > 0) {  // рывок без урона от касания; в конце удар о землю с ударной волной
        b.ch -= dt;
        bp = emove(bp, b.dir * (380 * dt));
        if (b.ch <= 0) {
            b.p = bp;
            bossShock(b, bp, p, 150, 35);
            b.stun = 0.5f;
        }
    } else {
        b.cd -= dt;
        if (vdist(bp, p) > 100) bp = emove(bp, toward(bp, p, ph2 ? 105.0f : 90.0f) * dt);
        if (b.atk_cd <= 0 && vdist(bp, p) < 140) {  // игрок рядом — бьёт кулаком
            b.atk = 0.8f;
            b.atk_w = 0.8f;
            b.atk_dir = vnorm(p - bp);
        } else if (b.cd <= 0) {
            b.cd = ph2 ? 3.0f : 4.2f;
            int k = b.nxt;
            b.nxt = (k + 1) % 3;
            V d = p - bp;
            if (k == 0) {
                b.tele = 0.6f;
                b.dir = vlen(d) > 0 ? vnorm(d) : V(0, 1);
            } else if (k == 1) {
                b.slam = 1.0f;
            } else {
                int n = ph2 ? 14 : 10;
                int base = rnd(0, 359);
                for (int i = 0; i < n; i++) {
                    V dv = vrot(V(1, 0), base + 360.0f * i / n);
                    EProj e;
                    e.p = bp;
                    e.v = dv * 250;
                    e.life = 1.9f;
                    e.dmg = 14;
                    g.eproj.push_back(e);
                }
                play(S_THROW);
            }
        }
    }
    b.p = bp;
    float frac = b.hp / b.mx;
    if (frac < 0.66f && !b.m1) {
        b.m1 = true;
        spawnMinions(add, b);
    }
    if (frac < 0.33f && !b.m2) {
        b.m2 = true;
        spawnMinions(add, b);
    }
    lst[bi] = b;
    for (auto& m : add) lst.push_back(m);
}
// ---------- животные и акулы ----------
static float riverDist(V q) {  // расстояние до ближайшей воды реки
    float best = 1e9f;
    for (auto& r : RIVERS)
        for (size_t i = 0; i + 1 < r.size(); i++) best = min(best, distSeg(q, r[i], r[i + 1]));
    return best - RIVER_W / 2.0f;
}
static void updateBird(Ent& a, float dt, V p) {  // птицы сидят и перелетают, пугливые
    a.t -= dt;
    float dist = vdist(a.p, p);
    if (!a.fly) {
        if (dist < 190 * stealthMul() && !invisOn()) {  // спугнули: взлетает прочь от игрока
            a.fly = true;
            a.t = rndf(2.5f, 4.5f);
            a.dir = dist > 0 ? vrot(vnorm(a.p - p), rndf(-40, 40)) : V(1, 0);
        } else if (a.t <= 0) {
            a.t = rndf(2, 5);
            if (chance(0.3f)) {
                a.fly = true;
                a.t = rndf(2, 4);
                a.dir = vrot(V(1, 0), (float)rnd(0, 359));
            }
        }
    } else {
        a.p = a.p + a.dir * (130 * dt);
        if (a.t <= 0) {
            a.fly = false;
            a.t = rndf(3, 7);
        }
    }
    if (coastE(a.p) < BEACH + 30) {  // у берега птицы разворачиваются к острову
        V back = vnorm(ISLE_C - a.p);
        a.dir = back;
        a.p = a.p + back * (130 * dt);
    }
}
static void updateLizard(Ent& a, float dt, V p) {  // вараны греются у рек и не отходят далеко от воды
    a.t -= dt;
    float dist = vdist(a.p, p);
    bool flee = dist > 0 && dist < 170 * stealthMul() && !invisOn();
    if (a.t <= 0) {
        a.t = rndf(1.5f, 3.5f);
        a.dir = chance(0.55f) ? vrot(V(1, 0), (float)rnd(0, 359)) : V(0, 0);
    }
    V np = a.p + (flee ? vnorm(a.p - p) * (130 * dt) : a.dir * (28 * dt));
    bool ok = coastE(np) >= BEACH + 40 && !inRiver(np, 4) && !inLake(np, 10) &&
              riverDist(np) < 200 && vdist(np, CRATER_P) >= CRATER_R;
    if (ok) a.p = np;
    else if (!flee) a.dir = V(0, 0);
}
static void updateAnimals(float dt, V p) {
    for (auto& a : g.an) {
        if (a.kind == K_BIRD) {
            updateBird(a, dt, p);
            continue;
        }
        if (a.kind == K_LIZARD) {
            updateLizard(a, dt, p);
            continue;
        }
        a.t -= dt;
        if (a.t <= 0) {
            a.t = rndf(1, 3);
            float mvc = a.kind == K_FISH ? 0.4f : (a.kind == K_TURTLE ? 0.5f : 0.7f);
            if (chance(mvc)) a.dir = vrot(V(1, 0), (float)rnd(0, 359));
            else a.dir = V(0, 0);
        }
        if (a.kind == K_FISH) {
            const Lake& lk = LAKES[a.lake];
            V d = a.p - lk.c;
            if (vlen(d) > lk.r * 0.8f) a.dir = -vnorm(d);
            a.p = a.p + a.dir * (12 * dt);
        } else if (a.kind == K_TURTLE) {
            V np = a.p + a.dir * (18 * dt);  // черепахи ползают только по пляжу
            if (inBeach(np) && !inRiver(np, 20)) a.p = np;
            else {
                a.dir = V(0, 0);
                a.t = 0.1f;
            }
        } else {
            float dist = vdist(a.p, p);
            float fr = (a.kind == K_RABBIT ? 220.0f : 260.0f) * stealthMul();
            float fs = a.kind == K_RABBIT ? 190.0f : (a.kind == K_RACCOON ? 170.0f : 150.0f);
            V step;
            if (dist > 0 && dist < fr && !invisOn()) step = vnorm(a.p - p) * (fs * dt);
            else step = a.dir * (40 * dt);
            V np = a.p + step;
            bool landOk = coastE(np) >= BEACH + (a.kind == K_RACCOON ? 40 : 30) && (a.kind != K_RACCOON || np.y <= SNOW_Y - 40.0f);
            if (landOk && !inLake(np, 10) && vdist(np, CRATER_P) >= CRATER_R) a.p = np;
        }
    }
}
static void updateSharks(float dt, V p) {
    if (onLand(p) || onDeck(p)) {
        g.swim = 0;
        g.sharks.clear();
        g.shark_warn = false;
        return;
    }
    g.swim += dt;
    if (g.swim > 4 && !g.shark_warn && diff != DF_PEACE) {
        g.shark_warn = true;
        say(T("sharks"));
    }
    if (g.swim > 5.5f && g.sharks.size() < 3 && diff != DF_PEACE && chance(0.05f)) {
        V q = p + vrot(V(380, 0), (float)rnd(0, 359));
        if (!onLand(q)) {
            Ent s;
            s.p = q;
            g.sharks.push_back(s);
        }
    }
    for (auto& s : g.sharks) {
        if (invisOn()) continue;
        s.dir = vnorm(p - s.p);  // акула плывёт мордой к игроку
        s.p = s.p + toward(s.p, p, 160) * dt;
        if (vdist(s.p, p) < 34) hurt(40 * dt);
    }
}

// ---------- смерть врагов, добыча ----------
static void reapList(vector<Ent>& lst, int area) {
    vector<Ent> dead, alive;
    for (auto& e : lst) (e.hp <= 0 ? dead : alive).push_back(e);
    if (dead.empty()) return;
    lst = alive;
    g.kills += (int)dead.size();
    addKills((int)dead.size());
    for (auto& e : dead) {
        if (e.stuck > 0) g.drops.push_back({e.p, D_ARROWS, e.stuck, area});
        if (e.kind == K_MINI) {
            g.drops.push_back({e.p, D_ARMOR, 35, area});
            say(T("armor_drop"));
        }
        if (e.kind == K_BOSS) {
            achUnlock(2);  // Боссоубийца
            g.boss_dead = true;
            g.caves[5].girl.exists = true;
            g.caves[5].girl.p = e.p;
            g.caves[5].girl.state = 0;
            say(T("boss_dead"));
            play(S_BOOM);
        }
    }
}
static void reap() {
    reapList(g.en, -1);
    reapList(g.vil, -1);
    for (int i = 0; i < 9; i++) reapList(g.caves[i].en, i);
    for (auto& a : g.an) {
        if (a.hp > 0) continue;
        addKills(1);
        if (a.stuck > 0) g.drops.push_back({a.p, D_ARROWS, a.stuck, -1});
        if (a.kind == K_TURTLE && chance(0.65f)) {
            g.drops.push_back({a.p, D_SHELL, 35, -1});
            say(T("shell_drop"));
        }
        if (a.kind == K_LIZARD && chance(0.65f)) {  // 65%: скрытная броня
            g.drops.push_back({a.p, D_STEALTH, 30, -1});
            say(T("stealth_drop"));
        }
        int heal = foodHp(a.kind);
        g.hp += heal;
        g.hunger = min(100.0f, g.hunger + foodHunger(a.kind));
        say(fmt(T("ate"), L(animalName(a.kind)), heal));
        a = newAnimal(a.kind, a.lake);
    }
}

// ---------- атака и коктейль ----------
// дымок и гильза у огнестрельного оружия
static void fireFx(bool flare) {
    V f = g.face, n(-f.y, f.x), muzzle = g.p + f * 30 + n * 8;
    int puffs = flare ? 5 : 3;
    for (int i = 0; i < puffs && g.fx.size() < 150; i++) {
        Fx x;
        x.p = muzzle;
        x.v = f * rndf(20, 70) + n * rndf(-25, 25);
        x.life = rndf(0.5f, 0.9f);
        x.size = flare ? rndf(6, 9) : rndf(4, 6);
        x.kind = 0;
        x.var = flare ? 1 : 0;
        g.fx.push_back(x);
    }
    Fx c;  // гильза вылетает вправо
    c.p = g.p + n * 10 + f * 8;
    c.v = n * rndf(70, 120) - f * rndf(0, 30);
    c.life = 0.9f;
    c.rot = rndf(0, 360);
    c.kind = 1;
    c.var = flare ? 1 : 0;
    g.fx.push_back(c);
}
static void sparkBurst(V q, int n) {  // искры при ударе
    for (int i = 0; i < n && g.fx.size() < 150; i++) {
        Fx x;
        x.p = q;
        x.v = vrot(V(rndf(60, 160), 0), (float)rnd(0, 359));
        x.life = rndf(0.18f, 0.35f);
        x.kind = 2;
        g.fx.push_back(x);
    }
}
static void doAttack() {
    const Weapon& w = WEAPONS[g.cur];
    V p = g.p;
    int am = w.ammo;
    if (w.ranged && am && ammoRef(am) <= 0) {
        g.cd = 0.5f;
        say(am == 1 ? T("no_arrows") : (am == 2 ? T("no_bullets") : (am == 4 ? T("no_flares") : T("no_acorns"))));
        play(S_CLICK);
        return;
    }
    if (!w.ranged && g.cur != W_CHAINSAW) {  // бензопила не тратит силы
        if (g.stam < 5) {
            g.cd = 0.4f;
            say(T("tired"));
            return;
        }
        g.stam -= 5;
    }
    g.cd = w.cd;
    g.swing = 0.15f;
    g.atk_dur = clampf(w.cd * 0.85f, 0.16f, 0.4f);  // анимация удара
    g.atk_t = g.atk_dur;
    g.atk_flip ^= 1;
    Ent* best = nullptr;
    for (Ent* e : curEn())
        if (vdist(e->p, p) < 450 && (!best || vdist(e->p, p) < vdist(best->p, p))) best = e;
    if (!best && g.mode == -1)
        for (auto& a : g.an)
            if (vdist(a.p, p) < 450 && (!best || vdist(a.p, p) < vdist(best->p, p))) best = &a;
    if (best) {
        V d = best->p - p;
        if (vlen(d) > 0) g.face = vnorm(d);
    }
    if (w.ranged) {
        if (am == 1) g.arrows--;
        if (am == 2) g.bullets--;
        if (am == 3) g.acorns--;
        if (am == 4) g.flares--;
        Proj pr;
        pr.p = p;
        pr.v = g.face * w.speed;
        pr.dmg = w.dmg * dmgMul();
        pr.life = 1.0f;
        pr.arrow = am == 1;
        pr.acorn = am == 3;
        pr.flare = am == 4;
        g.proj.push_back(pr);
        play(am == 1 ? S_ARROW : (am == 2 || am == 4 ? S_GUN : S_THROW));
        if (am == 2 || am == 4) fireFx(am == 4);  // дымок и гильза
    } else {
        bool hitAny = false;
        for (Ent* en : targets()) {
            if (en->kind == K_BIRD) continue;  // птиц ближним боем не достать
            float dd = vdist(en->p, p);
            if (dd < w.rng + 16) {
                hitAny = true;
                sparkBurst(en->p, g.cur == W_CHAINSAW ? 4 : 3);
                en->hp -= w.dmg * dmgMul();
                if (dd > 0 && (en->kind == K_NATIVE || en->kind == K_MUTANT))
                    en->p = emove(en->p, vnorm(en->p - p) * (g.cur == W_AXE ? 40.0f : 25.0f));
            }
        }
        play(hitAny ? S_HIT : S_SWING);
        if (g.cur == W_CHAINSAW && g.fx.size() < 150) {  // выхлоп бензопилы
            Fx x;
            x.p = g.p - g.face * 8;
            x.v = V(-g.face.y, g.face.x) * rndf(-15, 15) - g.face * 20;
            x.life = 0.6f;
            x.size = 4;
            g.fx.push_back(x);
        }
    }
}
// лак для волос: огнемёт, пока зажата атака; запас ровно 10 секунд работы и не восполняется
static void sprayTick(float dt) {
    if (g.spray <= 0) {
        if (g.cd <= 0) {
            g.cd = 0.8f;
            say(T("spray_empty"));
            play(S_CLICK);
        }
        return;
    }
    g.spray = max(0.0f, g.spray - dt);
    V p = g.p;
    Ent* best = nullptr;
    for (Ent* e : curEn())
        if (vdist(e->p, p) < 300 && (!best || vdist(e->p, p) < vdist(best->p, p))) best = e;
    if (best && vdist(best->p, p) > 0) g.face = vnorm(best->p - p);
    g.swing = 0.1f;
    for (Ent* e : curEn()) {  // поджигает всех в конусе перед игроком
        V d = e->p - p;
        float dd = vlen(d);
        if (dd < 40 || (dd < 175 && (d.x * g.face.x + d.y * g.face.y) / dd > 0.8f)) {
            e->burn = max(e->burn, 3.0f);
            e->hp -= WEAPONS[W_SPRAY].dmg * dt * dmgMul();
        }
    }
    V side(-g.face.y, g.face.x);
    for (int i = 0; i < 2 && g.jets.size() < 80; i++) {
        float dist = rndf(24, 160);
        g.jets.push_back(Flame(p + g.face * dist + side * (rndf(-0.25f, 0.25f) * dist), 0.28f));
    }
    g.spray_snd -= dt;
    if (g.spray_snd <= 0) {
        g.spray_snd = 0.22f;
        play(S_THROW);
    }
    if (g.spray <= 0) say(T("spray_empty"));
}
static void throwMolo() {  // бросает выбранное: молотов или взрывчатку
    if (g.ending) return;
    if (g.thr == 1 && g.expl <= 0) g.thr = 0;
    if (g.thr == 0 && g.molo <= 0 && g.expl > 0) g.thr = 1;
    bool ex = g.thr == 1;
    if ((ex ? g.expl : g.molo) <= 0) {
        say(T("no_molo"));
        return;
    }
    V p = g.p, d = g.face;
    float life = 0.7f;
    Ent* best = nullptr;
    for (Ent* e : curEn())
        if (vdist(e->p, p) < 520 && (!best || vdist(e->p, p) < vdist(best->p, p))) best = e;
    if (best) {
        V dv = best->p - p;
        if (vlen(dv) > 0) {
            d = vnorm(dv);
            life = min(1.3f, max(0.3f, vlen(dv) / 420.0f));
            g.face = d;
        }
    }
    if (ex) g.expl--;
    else g.molo--;
    play(S_THROW);
    Proj pr;
    pr.p = p;
    pr.v = d * 420;
    pr.life = life;
    pr.molo = !ex;
    pr.expl = ex;
    g.thr_dur = 0.3f;  // замах и бросок рукой; предмет вылетает в середине движения
    g.thr_t = g.thr_dur;
    g.thr_ex = ex;
    g.pend_on = true;
    g.pend_t = g.thr_dur * 0.5f;
    g.pend_pr = pr;
}

// ---------- обновление мира за кадр ----------
static void clearShots() {
    g.pend_on = false;
    g.proj.clear();
    g.flames.clear();
    g.eproj.clear();
}
// ---------- батончики и газировка ----------
static const float BAR_HP = 15, BAR_FOOD = 35, SODA_HP = 10, SODA_WATER = 40;
static const float SNACK_CRIT_HP = 10, SNACK_SAVE_HP = 25;  // порог «умираю» и сколько HP гарантирует спасение
static bool needSnack() { return g.hp < 100.0f || g.hunger < 100.0f || g.thirst < 100.0f; }
static void eatSnack(bool soda, bool autoSave) {
    if (soda) {
        g.sodas--;
        g.hp = min(100.0f, g.hp + SODA_HP);
        g.thirst = min(100.0f, g.thirst + SODA_WATER);
    } else {
        g.bars--;
        g.hp = min(100.0f, g.hp + BAR_HP);
        g.hunger = min(100.0f, g.hunger + BAR_FOOD);
    }
    if (autoSave) g.hp = max(g.hp, SNACK_SAVE_HP);
    say(T(autoSave ? (soda ? "auto_soda" : "auto_bar") : (soda ? "used_soda" : "used_bar")));
    play(S_PICKUP);
}
// ручное использование из инвентаря: можно всегда, пока хоть одна шкала не на 100%
static void useSnack(bool soda) {
    if ((soda ? g.sodas : g.bars) <= 0) return;
    if (!needSnack()) {
        say(T("snack_full"));
        return;
    }
    eatSnack(soda, false);
}
// автоспасение: на грани смерти (критическое HP, в том числе от голода и жажды) еда из инвентаря срабатывает сама
static void autoSaveSnack() {
    if (godOn() || g.ending || g.dead_snd || g.hp >= SNACK_CRIT_HP || (g.bars <= 0 && g.sodas <= 0)) return;
    bool soda;
    if (g.thirst <= 0 && g.sodas > 0) soda = true;        // умираешь от жажды — газировка
    else if (g.hunger <= 0 && g.bars > 0) soda = false;   // умираешь от голода — батончик
    else soda = g.bars <= 0;                              // иначе сначала батончик
    eatSnack(soda, true);
}
static void openChest(Chest& c) {
    c.got = true;
    play(S_CHEST);
    switch (c.kind) {
        case CK_EXPL: g.expl += c.n; say(fmt(T("found_expl"), c.n)); break;
        case CK_MOLO: g.molo += c.n; say(fmt(T("found_molo"), c.n)); break;
        case CK_MED: g.hp = min(100.0f, g.hp + c.n); say(fmt(T("found_med"), c.n)); break;
        case CK_SNACK:  // в инвентарь, а не сразу в рот
            g.bars += c.n;
            g.sodas += c.m;
            say(fmt(T("found_snack"), c.n, c.m));
            break;
        case CK_AMMO:
            g.arrows += c.n;
            g.bullets += c.m;
            say(fmt(T("found_ammo"), c.n, c.m));
            break;
        case CK_ARROWS: g.arrows += c.n; say(fmt(T("found_arrows"), c.n)); break;
        case CK_BULLETS: g.bullets += c.n; say(fmt(T("found_bullets"), c.n)); break;
        case CK_ACORNS: g.acorns += c.n; say(fmt(T("found_acorns"), c.n)); break;
        case CK_FLARES: g.flares += c.n; say(fmt(T("found_flares"), c.n)); break;
        default:
            g.owned.push_back(c.w);
            if (c.w == W_SPRAY) {
                g.spray = 10.0f;  // ровно 10 секунд работы на весь мир
                achUnlock(16);    // Красота требует жертв!
            }
            g.cur = c.w;
            say(fmt(T("found_w"), L(WEAPONS[c.w].name)));
    }
}
static void addStump(V p) {  // срубленное дерево оставляет пенёк (только для красоты, на игру не влияет)
    Deco d;
    d.p = p;
    d.a = ((int)(p.x * 7.0f) * 31 + (int)(p.y * 13.0f)) & 0x7fffffff;
    g.stumps.push_back(d);
    if (g.stumps.size() > 90) g.stumps.erase(g.stumps.begin());
}
static void updateOver(float dt, V p, bool isNight) {
    int mode = -1;
    (void)mode;
    if (!g.fly_said && fmodf(g.day, 90.0f) < 12) {
        g.fly_said = true;
        say(T("fly"));
    }
    for (size_t i = 0; i < g.trees.size(); i++)
        if (vdist(p, g.trees[i]) < 30) {
            addStump(g.trees[i]);
            g.trees[i] = randTree((int)i);
            int wn = hasWeapon(W_AXE) ? 3 : (hasWeapon(W_OLDAXE) ? 2 : 1);
            g.wood += wn;
            addWood(wn);
        }
    for (auto& h : g.huts)
        if (!h.looted && vdist(p, h.p) < 42) {
            h.looted = true;
            if (h.xbow) {
                g.owned.push_back(W_XBOW);
                g.cur = W_XBOW;
                say(fmt(T("found_w"), L(WEAPONS[W_XBOW].name)));
                play(S_CHEST);
            } else if (h.saw) {
                achUnlock(4);  // Гроза лесов
                g.owned.push_back(W_CHAINSAW);
                g.cur = W_CHAINSAW;
                say(fmt(T("found_w"), L(WEAPONS[W_CHAINSAW].name)));
                play(S_CHEST);
            } else if (h.spear && !hasWeapon(W_SPEAR)) {
                g.owned.push_back(W_SPEAR);
                g.cur = W_SPEAR;
                say(fmt(T("found_w"), L(WEAPONS[W_SPEAR].name)));
                play(S_CHEST);
            } else if (h.expl > 0) {
                g.expl += h.expl;
                say(fmt(T("hut_expl"), h.expl));
            } else if (h.molo > 0) {
                g.molo += h.molo;
                say(fmt(T("hut_molo"), h.molo));
            } else if (chance(0.5f)) {
                int n = rnd(3, 6);
                g.wood += n;
                addWood(n);
                say(fmt(T("hut_wood"), n));
                play(S_PICKUP);
            } else {
                int n = rnd(10, 20);
                g.hp += n;
                g.hunger = min(100.0f, g.hunger + 25);
                say(fmt(T("hut_heal"), n));
                play(S_PICKUP);
            }
        }
    for (auto& wp : g.wpicks)
        if (!wp.got && vdist(p, wp.p) < 45) {
            wp.got = true;
            if (wp.kind == WP_KATANA) {
                achUnlock(3);  // Сама острота
                g.owned.push_back(W_KATANA);
                g.cur = W_KATANA;
                say(fmt(T("found_w"), L(WEAPONS[W_KATANA].name)));
            } else {
                g.owned.push_back(W_FLARE);
                g.flares += 4;  // ровно 4 патрона на весь мир
                g.cur = W_FLARE;
                say(T("found_flare"));
            }
            play(S_CHEST);
        }
    if (!g.plane && vdist(p, PLANE_P) < 90) {
        g.plane = true;
        g.hp += 30;
        g.owned.push_back(W_OLDAXE);
        if (g.cur == W_FISTS) g.cur = W_OLDAXE;
        say(T("plane_med"));
        play(S_PICKUP);
    }
    if (!g.plane2 && vdist(p, PLANE2_P) < 80) {
        g.plane2 = true;
        g.hp += 20;
        g.molo += 3;
        say(T("plane2"));
        play(S_PICKUP);
    }
    for (auto& bu : g.bushes) {
        if (bu.ok) {
            if ((g.hp < 100 || g.hunger < 92) && vdist(p, bu.p) < 34) {
                bu.ok = false;
                bu.t = 60;
                g.hp += 6;
                g.hunger = min(100.0f, g.hunger + 8);
                g.thirst = min(100.0f, g.thirst + 4);
                say(T("berries"));
                play(S_PICKUP);
            }
        } else {
            bu.t -= dt;
            if (bu.t <= 0) bu.ok = true;
        }
    }
    for (auto& c : g.wchests)
        if (!c.got && vdist(p, c.p) < 50) openChest(c);
    for (auto& ac : g.acornList) {
        if (ac.ok) {
            if (vdist(p, ac.p) < 30) {
                ac.ok = false;
                ac.t = 70;
                g.acorns++;
                play(S_PICKUP);
            }
        } else {
            ac.t -= dt;
            if (ac.t <= 0) ac.ok = true;
        }
    }
    g.waveT -= dt;
    if (g.waveT <= 0) {  // волны появляются часто и ближе к тёмной воде
        g.waveT = rndf(0.25f, 0.9f);
        for (int k = 0; k < 6 && g.waves.size() < 18; k++) {
            V q = p + V(rndf(-W * 0.7f, W * 0.7f), rndf(-H * 0.7f, H * 0.7f));
            float dd = max(0.0f, -coastE(q));  // расстояние от берега
            if (onLand(q) || onDeck(q) || dd < 90) continue;
            float wgt = expf(-powf((dd - 300) / 200.0f, 2.0f));  // граница тёмной воды ~260
            if (rndf(0, 1) > wgt) continue;
            Wave wv;
            wv.p = q;
            wv.life = rndf(2.5f, 4.0f);
            g.waves.push_back(wv);
            break;
        }
    }
    for (size_t i = 0; i < g.waves.size();) {
        g.waves[i].age += dt;
        if (g.waves[i].age >= g.waves[i].life) g.waves.erase(g.waves.begin() + i);
        else i++;
    }
    if (!g.crater && vdist(p, CRATER_P) < CRATER_R + 45) {  // припасы на краю воронки
        g.crater = true;
        g.wood += 10;
        addWood(10);
        say(T("crater_sup"));
        play(S_PICKUP);
    }
    if (vdist(p, FIRE_P) < 60 && g.wood > 0 && g.fire <= 95.0f) {  // умная подкидка: только сколько нужно до 100%
        int need = (int)ceilf((100.0f - g.fire) / 10.0f - 0.001f);  // одно бревно = +10 к огню
        int use = min(g.wood, max(1, need));
        g.fire = min(100.0f, g.fire + use * 10);
        g.wood -= use;
    }
    g.fire = max(0.0f, g.fire - 3 * dt);
    if (g.fire > 0 && vdist(p, FIRE_P) < 150) g.hp += 5 * dt;
    spawnNight(p, isNight);
    updateEn(g.en, p, dt, 99999, true);
    updateEn(g.vil, p, dt, 99999, true);
    updateAnimals(dt, p);
    updateSharks(dt, p);
    for (auto& e : ENT)
        if (vdist(p, e.p) < 45) {
            g.back = e.p;
            g.mode = e.mode;
            g.p = ENTRY_SPAWN[e.mode];
            clearShots();
            say(L(entMsg(e.mode)));
            break;
        }
}

static bool updateCaveMode(float dt, V p, int mode) {
    bool moved = false;
    Cave& cv = g.caves[mode];
    if (p.y < 600)
        for (size_t i = 0; i < cv.en.size(); i++)
            if (cv.en[i].kind == K_BOSS) updateBoss(cv.en, i, p, dt);
    updateEn(cv.en, p, dt, 380, false);
    for (auto& c : cv.chests)
        if (!c.got && vdist(p, c.p) < 50) openChest(c);
    for (auto& it : cv.items)
        if (!it.got && vdist(p, it.p) < 42) {
            it.got = true;
            play(S_CHEST);
            if (it.kind == IT_CLIMB) {
                g.climb = true;
                say(T("got_climb"));
            } else if (it.kind == IT_FLASH) {
                g.flashlight = true;
                g.flashOn = false;
                say(T("got_flash"));
            } else {
                g.scuba = true;
                say(T("got_scuba"));
            }
        }
    for (size_t i = 0; i < cv.stones.size();) {
        if (vdist(p, cv.stones[i]) < 36) {
            cv.stones.erase(cv.stones.begin() + i);
            g.rocks++;
            play(S_PICKUP);
            say(fmt(T("got_stone"), g.rocks));
        } else i++;
    }
    if (cv.hasLever && g.rocks > 0 && cv.slots < 3 && vdist(p, cv.lever) < 70) {
        int put = min(g.rocks, 3 - cv.slots);
        g.rocks -= put;
        cv.slots += put;
        play(S_HIT);
        say(fmt(T("slot"), cv.slots));
        if (cv.slots >= 3 && !cv.gate) {
            cv.gate = true;
            play(S_BOOM);
            say(T("gate_open"));
        }
    }
    if (mode == 5) {
        Decor& dc = cv.decor;
        if (!dc.cardGot && vdist(p, dc.cardP) < 40) {
            dc.cardGot = true;
            g.card = true;
            play(S_CHEST);
            say(T("got_card"));
        }
        Girl& gl = cv.girl;
        if (gl.exists) {
            if (gl.state == 0 && vdist(p, gl.p) < 50) {
                gl.state = 1;
                g.carry = true;
                play(S_PICKUP);
                say(T("girl_pick"));
            } else if (gl.state == 1 && vdist(p, ALTAR_P) < 110) {
                gl.state = 2;
                gl.p = V(ALTAR_P.x + 75, ALTAR_P.y + 45);
                g.carry = false;
                g.gold = true;
                play(S_ARMOR);
                say(T("altar_reject"));
            }
        }
        if (vdist(p, COT_P) < 90 && g.msg_t <= 0) say(T("timmy_sleep"));
    }
    if (GEO[mode].has)
        for (auto& d : GEO[mode].doors) {
            bool& fl = doorFlag(cv, d.name);
            if (fl) continue;
            bool have = d.gold ? g.gold : g.card;
            if (have && vdist(p, V(d.r.x + d.r.w / 2.0f, d.r.y + d.r.h / 2.0f)) < 110) {
                fl = true;
                play(S_CHEST);
                say(T("door_open"));
            }
        }
    if (mode == 6 && p.x > MEDBAY.x && p.x < MEDBAY.x + MEDBAY.w && p.y > MEDBAY.y && p.y < MEDBAY.y + MEDBAY.h) g.hp += 15 * dt;
    for (auto& po : PORTALS[mode])
        if (vdist(p, po.pos) < 55) {
            if (po.to == -1) {
                g.mode = -1;
                g.p = g.back + V(0, 80);
            } else {
                g.mode = po.to;
                g.p = po.sp;
                if (hasPortalMsg(po.to)) say(L(portalMsg(po.to)));
            }
            clearShots();
            moved = true;
            break;
        }
    return moved;
}
// возрождение после смерти: обычная и мирный — вещи при тебе, сложная — вещи остаются в мешке на месте гибели
static void respawn() {
    if (diff == DF_HARD) {
        DeathBag b;
        b.mode = g.mode;
        b.p = g.p;
        b.owned = g.owned;
        b.armor = g.armor;
        b.wood = g.wood;
        b.molo = g.molo;
        b.arrows = g.arrows;
        b.bullets = g.bullets;
        b.rocks = g.rocks;
        b.acorns = g.acorns;
        b.flares = g.flares;
        b.expl = g.expl;
        b.bars = g.bars;
        b.sodas = g.sodas;
        b.stealth = g.stealth;
        b.spray = g.spray;
        b.flashlight = g.flashlight;
        b.climb = g.climb;
        b.scuba = g.scuba;
        b.card = g.card;
        b.gold = g.gold;
        g.bags.push_back(b);
        g.owned = {W_FISTS};
        g.cur = W_FISTS;
        g.armor = 0;
        g.wood = g.molo = g.arrows = g.bullets = g.rocks = g.acorns = g.flares = g.expl = 0;
        g.bars = g.sodas = 0;
        g.stealth = 0;
        g.spray = 0;
        g.flashlight = false;
        g.flashOn = false;
        g.climb = g.scuba = g.card = g.gold = false;
    }
    if (g.carry) {
        g.carry = false;
        Girl& gl = g.caves[5].girl;
        if (gl.state == 1) {
            gl.state = 0;
            gl.p = g.mode == 5 ? g.p : V(ALTAR_P.x - 120, ALTAR_P.y);
        }
    }
    g.hp = 100;
    g.hunger = max(g.hunger, 60.0f);
    g.thirst = max(g.thirst, 60.0f);
    g.cold = 0;
    g.stam = STAM_MAX;
    g.hurt_cd = 0;
    g.swim = 0;
    g.shark_warn = false;
    g.tired = false;
    g.dead_snd = false;
    g.dead_t = 0;
    g.cheat_open = false;
    g.note_open = -1;
    g.sharks.clear();
    g.eproj.clear();
    g.proj.clear();
    g.flames.clear();
    g.en.clear();
    g.mode = -1;
    g.p = g.back = SPAWN;
    g.face = V(0, 1);
    say(T(diff == DF_HARD ? "resp_hard" : "resp_norm"));
}

// взрыв взрывчатки: 56 урона всем в радиусе
static void explode(V at) {
    play(S_BOOM);
    g.blasts.push_back({at, 0.45f});
    for (Ent* e : targets())
        if (vdist(e->p, at) < 95) e->hp -= 56 * dmgMul();
    if (vdist(g.p, at) < 80) hurt(20);
}

static vector<int> invWeapons();
// «Зверь»: все пещеры зачищены, все сундуки и предметы в них забраны (в Мирном режиме врагов нет — не считается)
static bool allCavesLooted() {
    int tot = 0;
    for (int i = 0; i < 9; i++) {
        tot += g.cave_en0[i];
        const Cave& c = g.caves[i];
        if (!c.en.empty()) return false;
        for (auto& ch : c.chests)
            if (!ch.got) return false;
        for (auto& it : c.items)
            if (!it.got) return false;
    }
    return tot > 0;
}
enum { CL_ARROWS = 1, CL_BULLETS = 2, CL_ACORNS = 4, CL_MOLO = 8, CL_FLARES = 16, CL_EXPL = 32, CL_CLIMB = 64, CL_SCUBA = 128,
       CL_CARD = 256, CL_GOLD = 512, CL_BAR = 1024, CL_SODA = 2048, CL_ROCKS = 4096, CL_ARMOR = 8192, CL_STEALTH = 16384, CL_FLASH = 32768 };
static void updateAchChecks(int mode) {
    if (g.stealth >= 99.5f) achUnlock(17);  // Невидимка
    if (mode == -1 && !ach[18]) {           // Только для богатых: добрался до яхты
        float dx = max(max(DECKS[0].x - g.p.x, 0.0f), g.p.x - (DECKS[0].x + DECKS[0].w)), dy = max(max(DECKS[0].y - g.p.y, 0.0f), g.p.y - (DECKS[0].y + DECKS[0].h));
        if (dx * dx + dy * dy < 150.0f * 150.0f) achUnlock(18);
    }
    if (!ach[15] && allCavesLooted()) achUnlock(15);  // Зверь
    if (!ach[21]) {                                    // Коллекционер
        g.collW |= 1u;                                 // кулаки есть всегда
        for (int w : g.owned)
            if (w >= 0 && w < 16) g.collW |= 1u << w;
        g.coll |= (g.arrows > 0 ? CL_ARROWS : 0) | (g.bullets > 0 ? CL_BULLETS : 0) | (g.acorns > 0 ? CL_ACORNS : 0) |
                  (g.molo > 0 ? CL_MOLO : 0) | (g.flares > 0 ? CL_FLARES : 0) | (g.expl > 0 ? CL_EXPL : 0) |
                  (g.climb ? CL_CLIMB : 0) | (g.scuba ? CL_SCUBA : 0) | (g.card ? CL_CARD : 0) | (g.gold ? CL_GOLD : 0) |
                  (g.bars > 0 ? CL_BAR : 0) | (g.sodas > 0 ? CL_SODA : 0) | (g.rocks > 0 ? CL_ROCKS : 0) |
                  (g.armor > 0 ? CL_ARMOR : 0) | (g.stealth > 0 ? CL_STEALTH : 0) | (g.flashlight ? CL_FLASH : 0);
        unsigned need = CL_ARROWS | CL_BULLETS | CL_ACORNS | CL_MOLO | CL_CLIMB | CL_SCUBA | CL_CARD | CL_GOLD | CL_BAR | CL_SODA |
                        CL_ROCKS | CL_ARMOR | CL_STEALTH | CL_FLASH;
        if (hardItems()) need |= CL_FLARES;
        if (coreItems()) need |= CL_EXPL;
        bool ok = (g.coll & need) == need;
        for (int w : invWeapons())
            if (!(g.collW & (1u << w))) ok = false;
        if (ok) achUnlock(21);
    }
}
static bool updateGame(float dt, V mv, bool atk) {
    if (g.thr == 1 && g.expl <= 0) g.thr = 0;
    if (g.thr == 0 && g.molo <= 0 && g.expl > 0) g.thr = 1;
    V p = g.p;
    int mode = g.mode;
    if (vlen(mv) > 0) g.face = vnorm(mv);
    float push = vlen(mv);
    if (g.adren_cd > 0) g.adren_cd -= dt;
    if (g.adren > 0) g.adren -= dt;
    if (g.hp > 0 && g.hp < 50 && g.adren <= 0 && g.adren_cd <= 0) {  // адреналин: несколько секунд бесконечной выносливости
        g.adren = 6.0f;
        g.adren_cd = 40.0f;  // перезарядка считается с момента срабатывания
        g.tired = false;
        g.stam = STAM_MAX;
        say(T("adrenaline"));
    }
    if (g.adren > 0) {
        g.tired = false;
        g.stam = STAM_MAX;
    }
    bool sprint = push > 0.85f && g.stam > 0 && !g.tired;
    float speed = sprint ? 230.0f : (g.tired ? 100.0f : 150.0f);
    if (g.carry) speed *= 0.85f;
    bool swim = mode == -1 && !onDeck(p) && !iceAt(p) && (inLake(p) || !onLand(p));  // по льду идут, а не плывут
    if (swim) speed = min(speed, 100.0f);
    if (noclipOn()) {  // ноуклип: вода и препятствия не замедляют
        swim = false;
        speed = sprint ? 230.0f : 150.0f;
    }
    speed *= spdMul();
    V move = push > 0 ? vnorm(mv) * min(1.0f, push / 0.5f) : V(0, 0);
    g.climbing = false;
    if (noclipOn()) {
        p = p + move * (speed * dt);  // сквозь стены, камни, воду и границы
    } else if (mode >= 0 && GEO[mode].has) {
        int zn = zoneAt(p);
        if (zn == Z_CLIFF) speed = min(speed, 60.0f);  // по стене только медленно ползём
        else if (zn == Z_WATER) {
            speed = min(speed, 120.0f);
            swim = true;
        }
        V p0 = p;
        p = stepPlayer(p, move * (speed * dt));
        g.climbing = zoneAt(p) == Z_CLIFF;
        if (g.climbing) g.clm += vdist(p, p0) * 0.075f;
    } else if (mode == 6) {
        p = stepBase(p, move * (speed * dt));
    } else {
        p = p + move * (speed * dt);
        if (mode == -1 && vdist(p, CRATER_P) < CRATER_R && vdist(p, CRATER_P) > 1)  // воронка непроходима сверху
            p = CRATER_P + vnorm(p - CRATER_P) * (float)CRATER_R;
        if (mode == -1) p = mountainPush(p);  // на горы забраться нельзя
    }
    if (g.adren > 0) g.stam = STAM_MAX;
    else if (swim && push > 0) g.stam = max(0.0f, g.stam - 5 * dt);
    else if (sprint) g.stam = max(0.0f, g.stam - 16 * dt);
    else g.stam = min(STAM_MAX, g.stam + ((g.hunger > 20 && g.thirst > 20) ? 14.0f : 6.0f) * dt);
    if (g.stam <= 0 && !g.tired) {
        g.tired = true;
        say(T("tired"));
    } else if (g.tired && g.stam >= 30) {
        g.tired = false;
    }
    if (noclipOn()) {
        // границы карты отключены
    } else if (mode == -1) {
        p.x = clampf(p.x, MAP_MIN - OCEAN, MAP_MAX + OCEAN);
        p.y = clampf(p.y, MAP_MIN - OCEAN, MAP_MAX + OCEAN);
    } else {
        p.x = clampf(p.x, 20, SIZE_W[mode] - 20);
        p.y = clampf(p.y, 20, SIZE_H[mode] - 20);
    }
    g.p = p;
    // трещины льда: при беге по льду под ногами появляются трещины и слышен хруст
    if (mode == -1 && sprint && push > 0 && !noclipOn() && iceAt(p)) {
        if (vdist(p, g.crackLast) > 58) {
            g.crackLast = p;
            IceCrack c;
            c.p = p + V(rndf(-4, 4), rndf(-4, 4));
            c.life = rndf(4.0f, 5.5f);
            c.n = rnd(4, 7);
            float a0 = rndf(0, 6.2832f);
            for (int i = 0; i < c.n; i++) {
                c.a[i] = a0 + i * 6.2832f / c.n + rndf(-0.35f, 0.35f);
                c.l[i] = rndf(14, 34);
                c.bend[i] = rndf(-0.7f, 0.7f);
            }
            g.cracks.push_back(c);
            if (g.cracks.size() > 90) g.cracks.erase(g.cracks.begin());
            playVol(chance(0.5f) ? S_CRACK : S_CRACK2, rndf(0.65f, 0.9f));
        }
    } else {
        g.crackLast = V(-99999, -99999);
    }
    for (size_t i = 0; i < g.cracks.size();) {  // трещины со временем плавно исчезают
        g.cracks[i].age += dt;
        if (g.cracks[i].age >= g.cracks[i].life) g.cracks.erase(g.cracks.begin() + i);
        else i++;
    }

    // голод и жажда
    bool ocean = mode == -1 && !onLand(p) && !onDeck(p);
    g.hunger = max(0.0f, g.hunger - 0.17f * dt);
    g.thirst = max(0.0f, g.thirst - (ocean ? 0.5f : 0.25f) * dt);
    bool drink = mode == -1 && onLand(p) && inLake(p);  // пить можно только из озёр и рек на суше
    bool badWater = ocean || (mode >= 0 && GEO[mode].has && zoneAt(p) == Z_WATER);  // океан и вода в пещерах
    g.nodrink_t = max(0.0f, g.nodrink_t - dt);
    if (badWater && g.thirst < 80 && g.nodrink_t <= 0) {
        g.nodrink_t = 6;
        say(T("no_drink"));
    }
    if (drink) {
        if (g.thirst < 98) {
            g.thirst = min(100.0f, g.thirst + 30 * dt);
            if (!g.drinking) {
                g.drinking = true;
                say(T("drink"));
            }
        }
    } else {
        g.drinking = false;
    }
    if (g.hunger <= 0 && !godOn()) g.hp -= 1.2f * dt;
    if (g.thirst <= 0 && !godOn()) g.hp -= 1.6f * dt;
    if (g.hunger < 20 && !g.warn_h) {
        g.warn_h = true;
        say(T("hungry"));
    } else if (g.hunger > 40) g.warn_h = false;
    if (g.thirst < 20 && !g.warn_t) {
        g.warn_t = true;
        say(T("thirsty"));
    } else if (g.thirst > 40) g.warn_t = false;
    // холод в зимнем биоме
    bool snowy = mode == -1 && inSnowBiome(p);
    bool heat = false;
    if (mode == -1) {
        if (g.fire > 0 && vdist(p, FIRE_P) < 150) heat = true;
        for (auto& v : VILLAGES)
            if (vdist(p, v) < 110) heat = true;
    }
    // ночью на улице тоже холодно, но в 1.5 раза слабее, чем в зимнем биоме (скорости не складываются)
    const float COLD_WINTER = 4.5f;
    bool nightOut = mode == -1 && fmodf(g.day, 60.0f) > 30.0f;
    float coldRate = snowy ? COLD_WINTER : (nightOut ? COLD_WINTER / 1.5f : 0.0f);
    if (coldRate > 0 && !heat) g.cold = min(100.0f, g.cold + coldRate * dt);
    else g.cold = max(0.0f, g.cold - (mode == -1 ? 6.0f : 9.0f) * dt);
    if (g.cold >= 100 && !godOn()) g.hp -= 4.0f * dt;
    if (g.cold > 60 && !g.warn_c) {
        g.warn_c = true;
        say(T("cold_warn"));
    } else if (g.cold < 25) g.warn_c = false;
    if (g.note_open >= 0) {
        bool near = false;
        if (hasNotes(mode))
            for (auto& nt : noteList(mode))
                if (vdist(p, nt.p) < 100) near = true;
        if (!near) g.note_open = -1;
    }

    g.cd = max(0.0f, g.cd - dt);
    g.hurt_cd = max(0.0f, g.hurt_cd - dt);
    g.blk = max(0.0f, g.blk - dt);
    g.swing = max(0.0f, g.swing - dt);
    g.atk_t = max(0.0f, g.atk_t - dt);
    g.thr_t = max(0.0f, g.thr_t - dt);
    if (g.pend_on) {  // бросок вылетает из руки в середине замаха
        g.pend_t -= dt;
        if (g.pend_t <= 0) {
            g.pend_pr.p = g.p;
            g.proj.push_back(g.pend_pr);
            g.pend_on = false;
        }
    }
    for (size_t i = 0; i < g.fx.size();) {
        Fx& f = g.fx[i];
        f.t += dt;
        f.p = f.p + f.v * dt;
        f.v = f.v * (1.0f - min(1.0f, (f.kind == 1 ? 4.0f : 2.0f) * dt));
        if (f.t >= f.life) g.fx.erase(g.fx.begin() + i);
        else i++;
    }
    g.msg_t = max(0.0f, g.msg_t - dt);
    if (g.cur == W_SPRAY) {
        if (atk) sprayTick(dt);
    } else if (atk && g.cd <= 0) doAttack();
    for (size_t i = 0; i < g.jets.size();) {
        g.jets[i].t -= dt;
        if (g.jets[i].t <= 0) g.jets.erase(g.jets.begin() + i);
        else i++;
    }

    // снаряды
    vector<Ent*> lst = targets();
    vector<Ent*> burnable = curEn();
    for (size_t i = 0; i < g.proj.size();) {
        Proj& pr = g.proj[i];
        pr.p = pr.p + pr.v * dt;
        pr.life -= dt;
        bool remove = false;
        if (pr.molo || pr.expl) {
            bool boom = pr.life <= 0;
            for (Ent* e : burnable)
                if (vdist(e->p, pr.p) < 24) boom = true;
            if (boom) {
                if (pr.expl) {
                    explode(pr.p);
                } else {
                    g.flames.push_back({pr.p, 5.0f});
                    play(S_BOOM);
                }
                remove = true;
            }
        } else {
            for (Ent* e : lst)
                if (vdist(e->p, pr.p) < 22) {
                    e->hp -= pr.dmg;
                    if (pr.arrow) e->stuck++;
                    if (pr.flare && find(burnable.begin(), burnable.end(), e) != burnable.end()) e->burn = max(e->burn, 4.0f);  // сигнальный снаряд поджигает
                    play(S_HIT);
                    remove = true;
                    break;
                }
            if (pr.life <= 0) remove = true;
        }
        if (remove) g.proj.erase(g.proj.begin() + i);
        else i++;
    }
    for (size_t i = 0; i < g.flames.size();) {
        g.flames[i].t -= dt;
        if (g.flames[i].t <= 0) {
            g.flames.erase(g.flames.begin() + i);
            continue;
        }
        for (Ent* e : burnable)
            if (vdist(e->p, g.flames[i].p) < 75) e->burn = max(e->burn, 4.0f);
        i++;
    }
    for (size_t i = 0; i < g.blasts.size();) {
        g.blasts[i].t -= dt;
        if (g.blasts[i].t <= 0) g.blasts.erase(g.blasts.begin() + i);
        else i++;
    }
    for (Ent* e : burnable)
        if (e->burn > 0) {
            e->burn -= dt;
            e->hp -= 12 * dt;
        }
    for (size_t i = 0; i < g.eproj.size();) {
        EProj& ep = g.eproj[i];
        ep.p = ep.p + ep.v * dt;
        ep.life -= dt;
        if (vdist(ep.p, p) < 22) {
            hurt(ep.dmg);
            g.eproj.erase(g.eproj.begin() + i);
        } else if (ep.life <= 0 || !enemyOk(ep.p)) {
            g.eproj.erase(g.eproj.begin() + i);
        } else i++;
    }

    g.t += dt;
    g.play_t += dt;
    {  // раз в 20 секунд сохраняем накопленные счётчики
        static float saveT = 0;
        saveT += dt;
        if (saveT > 20.0f) {
            saveT = 0;
            if (totalsDirty) saveProgress();
        }
    }
    if (mode == -1) g.day += dt;
    if (g.day >= 60) achUnlock(5);  // Бессонная ночь: пережита первая ночь
    bool isNight = fmodf(g.day, 60.0f) > 30;
    if (mode == -1) updateOver(dt, p, isNight);
    else if (updateCaveMode(dt, p, mode)) return true;
    updateNightSounds(dt);
    updateWeather(dt);

    for (size_t i = 0; i < g.drops.size();) {
        Drop& dr = g.drops[i];
        if (dr.mode == g.mode && vdist(g.p, dr.p) < 38) {
            if (dr.kind == D_ARROWS) {
                g.arrows += dr.n;
                say(fmt(T("got_arrows"), dr.n));
                play(S_PICKUP);
            } else if (dr.kind == D_SHELL) {
                float add = dr.n * 0.5f;
                g.armor = min(100.0f, g.armor + add);
                say(fmt(T("got_shell"), (int)add));
                play(S_ARMOR);
            } else if (dr.kind == D_STEALTH) {
                g.stealth = min(100.0f, g.stealth + dr.n);
                say(fmt(T("got_stealth"), dr.n));
                play(S_ARMOR);
            } else {
                g.armor = min(100.0f, g.armor + dr.n);
                say(fmt(T("got_armor"), dr.n));
                play(S_ARMOR);
            }
            g.drops.erase(g.drops.begin() + i);
        } else i++;
    }
    for (size_t i = 0; i < g.bags.size();) {
        DeathBag& b = g.bags[i];
        if (b.mode == g.mode && vdist(g.p, b.p) < 55) {
            for (int w : b.owned)
                if (find(g.owned.begin(), g.owned.end(), w) == g.owned.end()) g.owned.push_back(w);
            g.armor = min(100.0f, g.armor + b.armor);
            g.wood += b.wood;
            g.molo += b.molo;
            g.arrows += b.arrows;
            g.bullets += b.bullets;
            g.rocks += b.rocks;
            g.acorns += b.acorns;
            g.flares += b.flares;
            g.expl += b.expl;
            g.bars += b.bars;
            g.sodas += b.sodas;
            g.stealth = min(100.0f, g.stealth + b.stealth);
            g.spray = min(10.0f, g.spray + b.spray);
            if (b.flashlight) g.flashlight = true;
            g.climb = g.climb || b.climb;
            g.scuba = g.scuba || b.scuba;
            g.card = g.card || b.card;
            g.gold = g.gold || b.gold;
            say(T("bag_got"));
            play(S_PICKUP);
            g.bags.erase(g.bags.begin() + i);
        } else i++;
    }
    reap();
    if (mode == 5) achUnlock(7);  // Эксперимент номер 32: вход в лабораторию
    if (mode >= 0 && g.cave_en0[mode] > 0 && g.caves[mode].en.empty()) achUnlock(6);  // Эхо криков: пещера зачищена
    if (g.armor >= 99.5f) achUnlock(13);  // Танк
    updateAchChecks(mode);
    autoSaveSnack();
    g.hp = clampf(g.hp, 0, 100);
    if (g.hp <= 0 && !g.dead_snd) {
        bool sharkNear = false;
        for (auto& s : g.sharks)
            if (vdist(s.p, g.p) < 70) sharkNear = true;
        if (mode == -1 && !onLand(g.p) && sharkNear) achUnlock(8);  // Не сбежишь!
        else if (g.cold >= 100 && mode == -1 && inSnowBiome(g.p)) achUnlock(9);  // Перевал Дятлова (только в зимнем биоме)
        g.dead_snd = true;
        play(S_DIE);
    }
    return false;
}


// ---------- рисование персонажей ----------
// ---------- общие помощники для детализации (цвет и стабильный шум) ----------
static inline unsigned natHash(unsigned x) {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}
static inline float natF(int seed, int k) {  // число 0..1, зависит только от seed и k
    return (natHash((unsigned)seed * 2654435761u + (unsigned)k * 40503u + 17u) & 0xFFFFu) / 65535.0f;
}
static inline int natSeed(V p) { return (int)(p.x * 7.0f) * 31 + (int)(p.y * 13.0f); }
static inline Col natMix(Col a, Col b, float k) {
    k = clampf(k, 0.0f, 1.0f);
    return C((int)(a.r + (b.r - a.r) * k), (int)(a.g + (b.g - a.g) * k), (int)(a.b + (b.b - a.b) * k), (int)(a.a + (b.a - a.a) * k));
}
static inline Col natShade(Col c, int d, int a = -1) {  // светлее (d > 0) или темнее (d < 0)
    auto cl = [](int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); };
    return C(cl(c.r + d), cl(c.g + d), cl(c.b + d), a < 0 ? c.a : a);
}
// камень: тень, тёмный бок, освещённая верхушка и блик
static void natRock(int x, int y, int rw, int rh, Col base, int alpha = 255) {
    if (rw < 1 || rh < 1) return;
    fellipse(x - rw + 2, y - rh / 3 + 2, 2 * rw, 2 * rh, C(0, 0, 0, 55 * alpha / 255));
    fellipse(x - rw, y - rh, 2 * rw, 2 * rh, natShade(base, -34, alpha));
    fellipse(x - rw + 1, y - rh + 1, max(1, 2 * rw - 3), max(1, 2 * rh - 3), natShade(base, 0, alpha));
    fellipse(x - rw * 2 / 3, y - rh * 2 / 3, max(1, rw), max(1, rh * 2 / 3), natShade(base, 26, alpha));
}

// =====================================================================
//  ДЕТАЛИЗАЦИЯ, ЧАСТЬ 2: звери, сундуки, хижины, самолёты, камни, горы, яхта, контейнеры, коты.
//  Те же правила: только рисование, свет слева-сверху, детали зависят от gfx (0 — просто, 2 — максимум).
// =====================================================================
static void natShadowE(int x, int y, int w, int h, int al = 50) { fellipse(x - w / 2, y - h / 2, w, h, C(0, 0, 0, al)); }
static inline Col natCream(Col c, float k) { return natMix(c, C(250, 244, 230), k); }

// ---------- звери ----------
static void drawTurtleD(int x, int y, int sg, bool moving, int seed) {
    float wk = moving ? sinf(g.t * 4 + seed * 0.3f) * 2.0f : 0.0f;
    Col skin = C(120, 152, 86), skinD = C(86, 118, 62), sh = C(70, 110, 55), shL = C(104, 150, 76), shD = C(46, 80, 40);
    natShadowE(x, y + 8, 34, 10, 55);
    fpoly({V(x - sg * 13.0f, y - 1.0f), V(x - sg * 21.0f, y + 2.0f), V(x - sg * 12.0f, y + 3.0f)}, skinD);  // хвостик
    for (int sx2 = -1; sx2 <= 1; sx2 += 2)  // лапы с коготками
        for (int sy2 = -1; sy2 <= 1; sy2 += 2) {
            int lx = x + sx2 * 10, ly = y + sy2 * 8 + (int)(wk * sx2 * sy2);
            fellipse(lx - 5, ly - 3, 10, 7, skinD);
            if (gfx >= 1) fellipse(lx - 4, ly - 3, 8, 5, skin);
            frect(lx + sx2 * 4 - 1, ly - 1, 2, 2, C(232, 228, 204));
        }
    int hx = x + sg * 15, hy = y - 2 + (int)(wk * 0.5f);
    fellipse(x + sg * 8 - 6, hy - 3, 12, 7, skinD);  // шея
    fcircle(hx, hy, 6, skin);
    fcircle(hx - 1, hy - 2, 3, natShade(skin, 18));
    fcircle(hx + sg * 3, hy - 2, 1, C(14, 14, 14));
    frect(hx + sg * 3 - 1, hy - 3, 1, 1, C(255, 255, 255));
    line((float)(hx + sg * 2), (float)(hy + 2), (float)(hx + sg * 6), (float)(hy + 1), 1, skinD);  // рот
    fellipse(x - 15, y - 11, 30, 22, shD);  // панцирь: ободок, купол, щитки
    fellipse(x - 13, y - 10, 26, 19, sh);
    if (gfx >= 1) {
        fellipse(x - 11, y - 9, 20, 12, shL);
        V hx6[6];
        for (int k = 0; k < 6; k++) hx6[k] = V(x + cosf(k * 1.0472f) * 6.0f, y - 1 + sinf(k * 1.0472f) * 4.0f);
        fpolyCore(hx6, 6, natShade(shL, 14));
        opolyN(hx6, 6, 1, shD);
        for (int k = 0; k < 6; k++) line(x + cosf(k * 1.0472f) * 6.0f, y - 1 + sinf(k * 1.0472f) * 4.0f, x + cosf(k * 1.0472f) * 12.0f, y - 1 + sinf(k * 1.0472f) * 8.0f, 1, shD);
        fellipse(x - 9, y - 8, 10, 3, C(255, 255, 255, 56));  // блик
    } else {
        line((float)(x - 9), (float)y, (float)(x + 9), (float)y, 1, shD);
    }
}
static void drawRaccoonD(int x, int y, int sg, bool moving, int seed) {
    float st = moving ? sinf(g.t * 7 + seed) * 3.0f : 0.0f;
    Col fur = C(122, 122, 130), furL = C(164, 164, 172), furD = C(86, 86, 96), dark = C(34, 34, 42);
    natShadowE(x, y + 11, 46, 9, 50);
    for (int i = 0; i < 6; i++) {  // хвост с кольцами
        int tx = x - sg * (12 + i * 5), ty = y - 7 - (i / 2) + (int)(sinf(g.t * 2 + i * 0.6f) * 1.5f);
        fcircle(tx, ty, 6 - i / 3, (i % 2 == 0 && i < 5) ? C(156, 156, 164) : dark);
    }
    for (int i = 0; i < 4; i++) {  // ноги
        int lx = x + sg * (i < 2 ? -10 + i * 5 : 6 + (i - 2) * 5) + (int)(st * (i % 2 ? 1 : -1));
        frect(lx - 1, y + 2, 4, 8, i % 2 ? furD : natShade(furD, 12));
        frect(lx - 1, y + 9, 5, 3, dark);
    }
    fellipse(x - 15, y - 12, 30, 18, fur);  // тело
    fellipse(x - 13, y - 12, 26, 7, furD);
    fellipse(x - 11, y - 3, 22, 7, furL);
    if (gfx >= 1)
        for (int k = 0; k < 6; k++) line((float)(x - 10 + k * 4), (float)(y - 10), (float)(x - 11 + k * 4), (float)(y - 6), 1, natShade(furD, -16, 160));
    int hx = x + sg * 15, hy = y - 6;
    fpoly({V(hx - 7.0f, hy - 5.0f), V(hx - 6.0f, hy - 14.0f), V(hx - 1.0f, hy - 8.0f)}, dark);  // уши
    fpoly({V(hx + 7.0f, hy - 5.0f), V(hx + 6.0f, hy - 14.0f), V(hx + 1.0f, hy - 8.0f)}, dark);
    fpoly({V(hx - 6.0f, hy - 7.0f), V(hx - 5.5f, hy - 12.0f), V(hx - 2.5f, hy - 8.0f)}, C(190, 160, 160));
    fpoly({V(hx + 6.0f, hy - 7.0f), V(hx + 5.5f, hy - 12.0f), V(hx + 2.5f, hy - 8.0f)}, C(190, 160, 160));
    fcircle(hx, hy, 8, furL);
    fellipse(hx - 8, hy + 1, 16, 7, C(234, 234, 238));  // светлые щёки
    fellipse(hx - 8, hy - 5, 16, 6, dark);              // «маска»
    fellipse(hx - 4, hy - 9, 8, 3, C(236, 236, 240));   // светлый лоб
    fellipse(hx + sg * 6 - 4, hy - 1, 9, 6, C(214, 214, 220));  // морда
    fcircle(hx + sg * 9, hy - 1, 2, dark);
    frect(hx + sg * 2 - 1, hy - 5, 3, 2, C(250, 250, 250));  // глаз
    frect(hx + sg * 2, hy - 5, 1, 2, C(10, 10, 12));
    if (gfx >= 1) {
        line((float)(hx + sg * 8), (float)(hy + 1), (float)(hx + sg * 15), (float)(hy - 1), 1, C(220, 220, 226));
        line((float)(hx + sg * 8), (float)(hy + 2), (float)(hx + sg * 15), (float)(hy + 3), 1, C(220, 220, 226));
    }
}
static void drawBirdD(int x, int y, int sg, bool fly, int kind, int seed) {
    Col bc = kind == 0 ? C(200, 70, 60) : (kind == 1 ? C(70, 120, 200) : C(150, 110, 70));
    Col bcD = natShade(bc, -44), bcL = natShade(bc, 36), belly = natCream(bc, 0.55f), beak = C(240, 190, 50);
    if (fly) {
        float fl = sinf(g.t * 18 + seed) * 9;
        natShadowE(x + 4, y + 16, 18, 6, 36);  // тень на земле
        fpoly({V(x - 2.0f, y - 4.0f), V(x - 10.0f, y - 9 - fl * 0.6f), V(x - 18.0f, y - 6 - fl), V(x - 13.0f, y + 3.0f)}, bc);  // крылья с перьями
        fpoly({V(x + 2.0f, y - 4.0f), V(x + 10.0f, y - 9 - fl * 0.6f), V(x + 18.0f, y - 6 - fl), V(x + 13.0f, y + 3.0f)}, bc);
        if (gfx >= 1) {
            fpoly({V(x - 8.0f, y - 2.0f), V(x - 17.0f, y - 8 - fl), V(x - 15.0f, y - 3 - fl * 0.5f)}, bcD);
            fpoly({V(x + 8.0f, y - 2.0f), V(x + 17.0f, y - 8 - fl), V(x + 15.0f, y - 3 - fl * 0.5f)}, bcD);
            line((float)(x - 3), (float)(y - 2), x - 14.0f, y - 6 - fl * 0.8f, 1, bcL);
            line((float)(x + 3), (float)(y - 2), x + 14.0f, y - 6 - fl * 0.8f, 1, bcL);
        }
        fpoly({V(x - sg * 6.0f, y - 1.0f), V(x - sg * 14.0f, y - 3.0f), V(x - sg * 14.0f, y + 3.0f)}, bcD);  // хвост
        fellipse(x - 7, y - 4, 14, 8, bc);
        fellipse(x - 5, y - 1, 10, 4, belly);
        fcircle(x + sg * 8, y - 3, 3, bc);
        fpoly({V(x + sg * 10.0f, y - 4.0f), V(x + sg * 15.0f, y - 3.0f), V(x + sg * 10.0f, y - 2.0f)}, beak);
        frect(x + sg * 8, y - 4, 1, 1, C(10, 10, 10));
    } else {
        natShadowE(x, y + 8, 18, 5, 44);
        fpoly({V(x - sg * 5.0f, y - 3.0f), V(x - sg * 16.0f, y + 4.0f), V(x - sg * 14.0f, y - 1.0f)}, bcD);  // хвост
        fpoly({V(x - sg * 5.0f, y - 1.0f), V(x - sg * 15.0f, y + 6.0f), V(x - sg * 11.0f, y + 2.0f)}, natShade(bcD, 12));
        line((float)(x - 2), (float)(y + 5), (float)(x - 2), (float)(y + 9), 1, C(90, 70, 40));  // лапки
        line((float)(x + 2), (float)(y + 5), (float)(x + 2), (float)(y + 9), 1, C(90, 70, 40));
        if (gfx >= 1) {
            line((float)(x - 4), (float)(y + 9), (float)(x - 1), (float)(y + 9), 1, C(90, 70, 40));
            line((float)(x), (float)(y + 9), (float)(x + 3), (float)(y + 9), 1, C(90, 70, 40));
        }
        fellipse(x - 8, y - 7, 16, 13, bc);  // тело
        fellipse(x - 6, y - 3, 12, 8, belly);
        fellipse(x - 7 - sg * 1, y - 6, 11, 8, bcD);  // сложенное крыло
        if (gfx >= 1) {
            line((float)(x - 5), (float)(y - 4), (float)(x - 5 - sg * 4), (float)(y + 1), 1, bcL);
            line((float)(x - 1), (float)(y - 4), (float)(x - 1 - sg * 4), (float)(y + 1), 1, bcL);
        }
        fcircle(x + sg * 6, y - 8, 5, bc);
        fcircle(x + sg * 5, y - 10, 2, bcL);
        if (kind == 0) fpoly({V(x + sg * 3.0f, y - 12.0f), V(x + sg * 1.0f, y - 18.0f), V(x + sg * 6.0f, y - 13.0f)}, bc);  // хохолок
        fpoly({V(x + sg * 10.0f, y - 8.0f), V(x + sg * 15.0f, y - 6.0f), V(x + sg * 10.0f, y - 5.0f)}, beak);
        line((float)(x + sg * 10), (float)(y - 6.5f), (float)(x + sg * 14), (float)(y - 6), 1, natShade(beak, -70));
        fcircle(x + sg * 7, y - 9, 1, C(20, 20, 20));
        frect(x + sg * 7 - 1, y - 10, 1, 1, C(255, 255, 255));
    }
}
static void drawLizardD(int x, int y, int sg, bool moving, int seed) {
    Col lc = C(88, 122, 62), ld = C(60, 90, 44), ll = C(130, 160, 90), belly = C(168, 176, 112);
    float wag = moving ? 1.0f : 0.4f;
    natShadowE(x - sg * 2, y + 8, 56, 10, 48);
    V prev(x - sg * 12.0f, y + 1.0f);
    for (int i = 1; i <= 7; i++) {  // хвост с поперечными полосами, виляет
        float t = i / 7.0f;
        V q(x - sg * (12 + t * 30), y + 2 + sinf(g.t * 3 + t * 3 + seed) * (2 + t * 3) * wag);
        line(prev.x, prev.y, q.x, q.y, max(2, 6 - i * 4 / 7), (i % 2) ? ld : lc);
        prev = q;
    }
    float st = moving ? sinf(g.t * 8 + seed) * 3.0f : 0.0f;
    for (int lx : {-8, 8}) {  // лапы: бедро, голень, коготки
        for (int sd = -1; sd <= 1; sd += 2) {
            float sw = st * (lx > 0 ? 1 : -1) * sd;
            V k0(x + lx, y + sd * 3.0f), k1(x + lx - sg * 3 + sw, y + sd * 7.0f), k2(x + lx + sg * 4 + sw, y + sd * 9.0f);
            line(k0.x, k0.y, k1.x, k1.y, 3, ld);
            line(k1.x, k1.y, k2.x, k2.y, 2, ld);
            if (gfx >= 1) frect((int)k2.x - 1, (int)k2.y + (sd > 0 ? 0 : -2), 3, 2, C(220, 214, 180));
        }
    }
    fellipse(x - 17, y - 7, 34, 13, lc);  // туловище
    fellipse(x - 15, y - 7, 30, 5, ld);
    fellipse(x - 13, y - 1, 26, 5, belly);
    for (int k = 0; k < (gfx >= 1 ? 9 : 3); k++) {  // чешуя и пятна
        int px = x - 14 + (int)(natF(seed, k) * 28), py = y - 5 + (int)(natF(seed, 20 + k) * 8);
        frect(px, py, 2, 2, k % 2 ? C(206, 200, 100) : ll);
    }
    fellipse(x + sg * 16 - 7, y - 6, 14, 10, lc);  // голова
    fellipse(x + sg * 18 - 5, y - 4, 10, 6, ll);
    fcircle(x + sg * 19, y - 4, 2, C(240, 220, 60));
    frect(x + sg * 19, y - 5, 1, 3, C(10, 10, 10));
    frect(x + sg * 24 - 1, y - 4, 1, 1, ld);
    line((float)(x + sg * 14), (float)(y - 1), (float)(x + sg * 25), (float)(y - 1), 1, ld);
    if (gfx >= 1 && sinf(g.t * 1.3f + seed) > 0.9f) {  // язык
        line((float)(x + sg * 25), (float)(y - 1), (float)(x + sg * 31), (float)(y - 1), 1, C(220, 60, 80));
        line((float)(x + sg * 31), (float)(y - 1), (float)(x + sg * 34), (float)(y - 3), 1, C(220, 60, 80));
        line((float)(x + sg * 31), (float)(y - 1), (float)(x + sg * 34), (float)(y + 1), 1, C(220, 60, 80));
    }
}
static void drawFishD(int x, int y, int sg, int var, int seed) {
    static const Col pal[8] = {C(255, 150, 50), C(70, 150, 240), C(250, 220, 60), C(230, 70, 70), C(90, 205, 120), C(175, 105, 225), C(60, 210, 210), C(250, 135, 190)};
    Col fc = pal[var & 7], fd = C((int)(fc.r * 0.68f), (int)(fc.g * 0.68f), (int)(fc.b * 0.68f)), fl = natShade(fc, 58);
    float w = sinf(g.t * 9 + seed) * 3;
    fellipse(x - 10, y + 2, 20, 6, C(0, 20, 50, 40));  // тень в воде
    fpoly({V(x - sg * 7.0f, y + 0.0f), V(x - sg * 17.0f, y - 6 + w), V(x - sg * 14.0f, y + w * 0.5f), V(x - sg * 17.0f, y + 6 + w)}, fd);  // хвост с вырезом
    if (gfx >= 1) {
        line((float)(x - sg * 9), (float)y, x - sg * 16.0f, y - 4 + w, 1, fc);
        line((float)(x - sg * 9), (float)y, x - sg * 16.0f, y + 4 + w, 1, fc);
    }
    fpoly({V(x - sg * 2.0f, y - 5.0f), V(x - sg * 5.0f, y - 10.0f), V(x + sg * 4.0f, y - 5.0f)}, fd);  // спинной плавник
    fellipse(x - 10, y - 6, 20, 12, fd);  // тело
    fellipse(x - 9, y - 5, 18, 10, fc);
    fellipse(x - 7, y + 0, 14, 4, fl);    // светлое брюхо
    if (gfx >= 1) {
        fellipse(x - 7, y - 5, 12, 2, C(255, 255, 255, 70));
        if (var & 8) for (int k = 0; k < 3; k++) line((float)(x - 6 + k * 4), (float)(y - 4), (float)(x - 6 + k * 4), (float)(y + 3), 1, fd);  // полоски
        else for (int k = 0; k < 4; k++) frect(x - 6 + k * 3, y - 3 + (k % 2) * 3, 2, 2, fd);  // пятнышки
        fpoly({V(x - sg * 1.0f, y + 2.0f), V(x - sg * 5.0f, y + 7.0f), V(x + sg * 2.0f, y + 4.0f)}, fd);  // грудной плавник
        line((float)(x + sg * 3), (float)(y - 4), (float)(x + sg * 3), (float)(y + 3), 1, fd);  // жабры
    }
    fcircle(x + sg * 6, y - 1, 2, C(250, 250, 250));
    frect(x + sg * 6, y - 1, 2, 2, C(14, 14, 14));
}

// ---------- сундуки ----------
static void natRivets(int cx, int cy, Col c) {
    if (gfx == 0) return;
    for (int sx2 = -1; sx2 <= 1; sx2 += 2)
        for (int sy2 = -1; sy2 <= 1; sy2 += 2) {
            frect(cx + sx2 * 21 - 1, cy + sy2 * 14 - 1, 3, 3, natShade(c, -40));
            frect(cx + sx2 * 21 - 1, cy + sy2 * 14 - 1, 2, 2, natShade(c, 40));
        }
}
static void natBand(int x, int y, int w, int h, Col c) {
    frect(x, y, w, h, c);
    frect(x, y, w, 1, natShade(c, 44));
    frect(x, y + h - 1, w, 1, natShade(c, -50));
}
static void natChestBody(int cx, int cy, Col body, bool wood) {
    fellipse(cx - 31, cy + 9, 64, 16, C(0, 0, 0, 66));  // тень
    frect(cx - 25, cy - 18, 50, 36, natShade(body, -50));
    frect(cx - 24, cy - 17, 48, 34, body);
    frect(cx - 24, cy - 17, 48, 12, natShade(body, 20));  // крышка светлее
    frect(cx - 24, cy - 17, 48, 2, natShade(body, 46));
    frect(cx - 24, cy - 6, 48, 2, natShade(body, -42));
    frect(cx - 24, cy - 17, 4, 34, natShade(body, 14, 120));
    frect(cx + 19, cy - 17, 5, 34, natShade(body, -36, 130));
    frect(cx - 24, cy + 13, 48, 4, natShade(body, -54));
    if (wood && gfx >= 1) {
        for (int k = -15; k <= 15; k += 10) line((float)(cx + k), (float)(cy - 4), (float)(cx + k), (float)(cy + 13), 1, natShade(body, -34, 150));
        for (int k = 0; k < 5; k++) line((float)(cx - 20 + k * 9), (float)(cy - 14 + (k % 2) * 3), (float)(cx - 15 + k * 9), (float)(cy - 14 + (k % 2) * 3), 1, natShade(body, -26, 130));
    }
    natRivets(cx, cy, body);
}
static void natLockPlate(int cx, int cy, Col metal) {
    frect(cx - 5, cy - 8, 10, 12, natShade(metal, -50));
    frect(cx - 4, cy - 7, 8, 10, metal);
    frect(cx - 4, cy - 7, 8, 2, natShade(metal, 46));
    frect(cx - 1, cy - 4, 2, 3, C(20, 14, 10));
    fcircle(cx, cy - 4, 1, C(20, 14, 10));
}
static void drawChestD(int cx, int cy, int kind) {
    if (kind == CK_MOLO) {
        natChestBody(cx, cy, C(110, 35, 30), true);
        natBand(cx - 25, cy - 4, 50, 8, C(255, 140, 30));
        if (gfx >= 1) for (int k = -24; k < 24; k += 8) line((float)(cx + k), (float)(cy - 3), (float)(cx + k + 4), (float)(cy + 3), 1, C(120, 50, 10));  // предупредительные штрихи
        fpoly({V((float)cx, cy + 6.0f), V(cx - 4.0f, cy + 15.0f), V(cx + 4.0f, cy + 15.0f)}, C(255, 190, 60));  // язычок пламени
        fcircle(cx, cy - 24, 6, C(150, 110, 20));
        fcircle(cx, cy - 24, 5, C(255, 200, 60));
        frect(cx - 3, cy - 27, 2, 2, C(255, 245, 200));
    } else if (kind == CK_MED) {
        natChestBody(cx, cy, C(235, 235, 240), false);
        frect(cx - 5, cy - 15, 10, 30, C(150, 20, 20));  // крест с обводкой
        frect(cx - 15, cy - 5, 30, 10, C(150, 20, 20));
        frect(cx - 4, cy - 14, 8, 28, C(214, 42, 42));
        frect(cx - 14, cy - 4, 28, 8, C(214, 42, 42));
        frect(cx - 4, cy - 14, 2, 28, C(240, 100, 100));
        frect(cx - 8, cy - 23, 16, 5, C(160, 164, 172));  // ручка
        frect(cx - 8, cy - 23, 16, 1, C(220, 224, 230));
        frect(cx - 23, cy + 2, 3, 6, C(160, 164, 172));  // застёжки
        frect(cx + 20, cy + 2, 3, 6, C(160, 164, 172));
    } else if (kind == CK_SNACK) {
        natChestBody(cx, cy, C(215, 150, 60), false);
        frect(cx - 3, cy - 17, 6, 34, C(232, 204, 140));  // скотч
        line((float)(cx - 24), (float)(cy - 11), (float)(cx + 24), (float)(cy - 11), 1, natShade(C(215, 150, 60), -40));
        frect(cx - 20, cy - 12, 22, 10, C(120, 70, 35));   // батончик в обёртке
        frect(cx - 20, cy - 12, 22, 2, C(160, 104, 60));
        frect(cx - 14, cy - 9, 10, 4, C(240, 220, 160));
        frect(cx + 6, cy - 14, 12, 22, C(46, 130, 200));   // банка газировки
        frect(cx + 6, cy - 14, 12, 4, C(214, 228, 238));
        frect(cx + 6, cy - 14, 3, 22, C(120, 190, 240));
        frect(cx + 11, cy - 6, 5, 6, C(240, 240, 245));
    } else if (kind == CK_ARROWS || kind == CK_BULLETS || kind == CK_AMMO || kind == CK_FLARES) {
        natChestBody(cx, cy, C(50, 70, 100), false);
        natBand(cx - 25, cy - 4, 50, 8, C(170, 190, 215));
        frect(cx - 5, cy - 28, 10, 11, C(150, 170, 195));  // ручка
        frect(cx - 3, cy - 26, 6, 7, C(30, 40, 60));
        frect(cx - 5, cy - 28, 10, 2, C(220, 232, 246));
        for (int sx2 = -1; sx2 <= 1; sx2 += 2) {  // замки-защёлки
            frect(cx + sx2 * 14 - 3, cy - 8, 6, 8, C(120, 134, 154));
            frect(cx + sx2 * 14 - 1, cy - 6, 2, 3, C(20, 24, 34));
        }
        Col mark = kind == CK_ARROWS ? C(214, 180, 110) : (kind == CK_BULLETS ? C(244, 200, 70) : (kind == CK_FLARES ? C(230, 70, 50) : C(235, 235, 240)));
        frect(cx - 12, cy + 6, 24, 5, mark);  // трафарет-метка типа боезапаса
        if (gfx >= 1) for (int k = -10; k < 11; k += 4) frect(cx + k, cy + 7, 2, 3, natShade(mark, -70));
    } else if (kind == CK_EXPL) {
        natChestBody(cx, cy, C(60, 70, 50), true);
        natBand(cx - 25, cy - 4, 50, 8, C(240, 210, 50));
        for (int k = -24; k < 24; k += 8) line((float)(cx + k), (float)(cy - 4), (float)(cx + k + 4), (float)(cy + 3), 2, C(30, 30, 30));  // опасная полоса
        fcircle(cx, cy - 24, 6, C(120, 20, 14));
        fcircle(cx, cy - 24, 5, C(230, 60, 40));
        frect(cx - 3, cy - 27, 2, 2, C(255, 190, 170));
        frect(cx - 1, cy + 6, 2, 6, C(240, 210, 50));  // знак «!»
        frect(cx - 1, cy + 13, 2, 2, C(240, 210, 50));
    } else if (kind == CK_ACORNS) {
        natChestBody(cx, cy, C(100, 75, 40), true);
        natBand(cx - 25, cy - 4, 50, 8, C(150, 175, 80));
        if (gfx >= 1) for (int k = -20; k <= 20; k += 10) fpoly({V((float)cx + k, cy - 2.0f), V(cx + k + 3.0f, cy), V((float)cx + k, cy + 2.0f)}, C(90, 120, 50));  // листики на ленте
        fellipse(cx - 5, cy - 28, 10, 9, C(150, 100, 50));  // жёлудь
        fellipse(cx - 6, cy - 30, 12, 6, C(100, 70, 35));
        frect(cx - 1, cy - 33, 2, 3, C(80, 55, 30));
        frect(cx - 3, cy - 27, 2, 3, C(196, 146, 90));
    } else {  // сундук с сокровищами: округлая крышка, золотые уголки и замок
        natChestBody(cx, cy, C(120, 80, 30), true);
        fellipse(cx - 25, cy - 24, 50, 14, natShade(C(120, 80, 30), 14));  // выпуклая крышка
        fellipse(cx - 24, cy - 23, 48, 6, natShade(C(120, 80, 30), 46, 140));
        natBand(cx - 25, cy - 4, 50, 8, C(230, 190, 40));
        for (int sx2 = -1; sx2 <= 1; sx2 += 2) {
            natBand(cx + sx2 * 17 - 3, cy - 20, 6, 38, C(214, 172, 38));  // вертикальные ленты
            natBand(cx + sx2 * 25 - 3, cy + 10, 6, 8, C(230, 190, 40));    // угловые накладки
        }
        natLockPlate(cx, cy, C(236, 198, 60));
    }
}

// ---------- хижины ----------
static void natThatchRoof(int x, int y, int hw, int topY, int baseY) {
    (void)y;  // соломенная кровля: слои соломы, бахрома, свет и тень
    Col straw = C(170, 132, 70), strawD = natShade(straw, -34), strawL = natShade(straw, 30);
    fpoly({V((float)x - hw, (float)baseY), V((float)x, (float)topY), V((float)x + hw, (float)baseY)}, straw);
    fpoly({V((float)x, (float)topY), V((float)x + hw, (float)baseY), V((float)x + 4, (float)baseY)}, natShade(straw, -22));  // тень справа
    if (gfx >= 1) {
        fpoly({V((float)x - hw, (float)baseY), V((float)x, (float)topY), V((float)x - hw * 0.45f, (float)baseY)}, natShade(straw, 14));  // свет слева
        for (int k = 1; k <= 5; k++) {  // ряды соломы
            float t = k / 6.0f;
            float yy = baseY + (topY - baseY) * t, hh = hw * (1 - t);
            line(x - hh, yy, x + hh, yy, 1, strawD);
            for (int j = -3; j <= 3; j++) line(x + j * hh / 3.2f, yy, x + j * hh / 3.2f - 1, yy + 6, 1, k % 2 ? strawD : strawL);
        }
        for (int j = -4; j <= 4; j++) fpoly({V(x + j * hw / 4.5f - 3.0f, (float)baseY), V(x + j * hw / 4.5f + 3.0f, (float)baseY), V(x + j * hw / 4.5f, (float)baseY + 5)}, j % 2 ? strawD : straw);  // бахрома
    }
    line((float)x, (float)topY, (float)(x - hw), (float)baseY, 2, strawL);
    opoly({V((float)x - hw, (float)baseY), V((float)x, (float)topY), V((float)x + hw, (float)baseY)}, 2, natShade(straw, -62));
    line((float)(x - 4), (float)(topY + 2), (float)(x + 5), (float)(topY - 6), 2, C(90, 64, 34));  // скрещённые жерди на макушке
    line((float)(x + 4), (float)(topY + 2), (float)(x - 5), (float)(topY - 6), 2, C(90, 64, 34));
}
static void drawStiltHutD(int x, int y, bool looted) {
    Col wood = C(104, 74, 46), woodL = C(150, 112, 72);
    fellipse(x - 40, y + 22, 84, 16, C(0, 0, 0, 56));
    for (int dx : {-28, -10, 10, 28}) {  // сваи с бликом
        line((float)(x + dx), (float)(y + 6), (float)(x + dx), (float)(y + 28), 5, wood);
        line((float)(x + dx - 1), (float)(y + 6), (float)(x + dx - 1), (float)(y + 28), 1, woodL);
    }
    if (gfx >= 1) {  // перекрёстные связки между сваями
        line((float)(x - 28), (float)(y + 10), (float)(x - 10), (float)(y + 26), 2, natShade(wood, -14));
        line((float)(x - 10), (float)(y + 10), (float)(x - 28), (float)(y + 26), 2, natShade(wood, -14));
        line((float)(x + 10), (float)(y + 10), (float)(x + 28), (float)(y + 26), 2, natShade(wood, -14));
        line((float)(x + 28), (float)(y + 10), (float)(x + 10), (float)(y + 26), 2, natShade(wood, -14));
        frect(x - 30, y + 22, 60, 2, C(190, 214, 230, 120));  // отблеск воды у свай
    }
    frect(x - 36, y - 2, 72, 10, woodL);  // настил
    frect(x - 36, y + 6, 72, 2, natShade(woodL, -40));
    for (int dx = -30; dx < 36; dx += 12) line((float)(x + dx), (float)(y - 2), (float)(x + dx), (float)(y + 8), 1, C(110, 78, 48));
    frect(x - 27, y - 32, 54, 30, C(176, 134, 84));  // стены из досок
    frect(x - 27, y - 32, 5, 30, C(196, 154, 102));
    frect(x + 22, y - 32, 5, 30, C(138, 100, 62));
    for (int dx = -20; dx < 27; dx += 10) line((float)(x + dx), (float)(y - 32), (float)(x + dx), (float)(y - 2), 1, C(128, 92, 58));
    if (gfx >= 1) {  // окошко с ставней
        frect(x + 10, y - 26, 11, 10, C(60, 40, 24));
        frect(x + 11, y - 25, 9, 8, looted ? C(30, 22, 16) : C(250, 214, 120));
        frect(x + 7, y - 26, 4, 10, C(140, 100, 60));
        line((float)(x + 15), (float)(y - 25), (float)(x + 15), (float)(y - 17), 1, C(60, 40, 24));
    }
    natThatchRoof(x, y - 66, 42, y - 66, y - 30);
    frect(x - 9, y - 18, 18, 16, C(110, 78, 48));  // дверная рама
    frect(x - 7, y - 16, 14, 14, looted ? C(40, 25, 15) : C(20, 10, 5));
    line((float)(x + 38), (float)(y + 2), (float)(x + 46), (float)(y + 28), 3, wood);  // лесенка
    line((float)(x + 46), (float)(y + 2), (float)(x + 54), (float)(y + 28), 3, wood);
    for (int k = 0; k < 4; k++) line(x + 40 + k * 2.0f, y + 6 + k * 6.0f, x + 50 + k * 2.0f, y + 6 + k * 6.0f, 2, C(130, 96, 60));
    if (gfx >= 1) {  // сохнущая рыба на перилах
        line((float)(x - 36), (float)(y - 8), (float)(x - 22), (float)(y - 8), 1, C(80, 60, 36));
        for (int k = 0; k < 3; k++) fellipse(x - 34 + k * 5, y - 7, 4, 8, C(150, 170, 180));
    }
    if (!looted) {
        fcircle(x, y - 72, 5, C(255, 215, 60));
        frect(x - 2, y - 75, 2, 2, C(255, 250, 210));
    }
}
static void drawHutD(int x, int y, bool looted) {
    fellipse(x - 42, y + 12, 86, 22, C(0, 0, 0, 58));
    fcircle(x, y, 30, C(98, 70, 42));  // глиняная стена
    fcircle(x - 1, y - 1, 29, C(125, 90, 55));
    if (gfx >= 1) {
        for (int k = 0; k < 10; k++) {  // каменная кладка у основания и вмятины глины
            float a = k * 0.628f + 0.3f;
            natRock(x + (int)(cosf(a) * 26), y + 6 + (int)(sinf(a) * 20), 5, 4, C(120 + (k % 3) * 10, 112, 104));
        }
        fellipse(x - 20, y - 6, 12, 5, C(146, 110, 70, 150));
        fellipse(x + 8, y + 4, 12, 5, C(104, 74, 46, 150));
    }
    natThatchRoof(x, y - 54, 38, y - 54, y - 6);
    frect(x - 9, y + 0, 18, 28, C(92, 64, 36));  // дверная рама
    frect(x - 7, y + 2, 14, 24, looted ? C(40, 25, 15) : C(20, 10, 5));
    if (gfx >= 1) {
        frect(x - 7, y + 2, 14, 2, C(70, 48, 26));
        if (looted) fpoly({V(x - 7.0f, y + 2.0f), V(x + 1.0f, y + 2.0f), V(x - 3.0f, y + 14.0f)}, C(150, 70, 50));  // откинутый полог
        fellipse(x + 15, y + 15, 10, 12, C(160, 90, 56));  // глиняный горшок у входа
        fellipse(x + 15, y + 13, 10, 4, C(60, 36, 24));
        fellipse(x + 16, y + 16, 3, 6, C(196, 126, 90, 160));
    }
    if (!looted) {
        fcircle(x, y - 62, 5, C(255, 215, 60));
        frect(x - 2, y - 65, 2, 2, C(255, 250, 210));
    }
}

// ---------- обломки самолётов ----------
static void natDebris(int cx, int cy, int seed, int rmin, int rmax, int n, Col c) {  // осколки обшивки вокруг
    for (int k = 0; k < n; k++) {
        float a = natF(seed, k) * 6.2832f, rr = rmin + natF(seed, 40 + k) * (rmax - rmin);
        float px = cx + cosf(a) * rr, py = cy + sinf(a) * rr * 0.8f, sz = 3 + natF(seed, 80 + k) * 6, ra = natF(seed, 120 + k) * 6.2832f;
        fpoly({V(px + cosf(ra) * sz, py + sinf(ra) * sz), V(px + cosf(ra + 2.2f) * sz * 0.8f, py + sinf(ra + 2.2f) * sz * 0.8f), V(px + cosf(ra + 4.0f) * sz * 0.6f, py + sinf(ra + 4.0f) * sz * 0.6f)}, k % 2 ? c : natShade(c, -30));
        if (gfx >= 1) line(px, py, px + cosf(ra) * sz, py + sinf(ra) * sz, 1, natShade(c, 50, 160));
    }
}
static void natSmoke(int x, int y, float ph0, int n) {  // тонкий дымок от обломков
    if (gfx == 0) return;
    for (int j = 0; j < n; j++) {
        float ph = fmodf(g.t * 0.22f + ph0 + j / (float)n, 1.0f);
        fcircle(x + (int)(sinf(g.t * 0.7f + j * 2.0f) * 8 * ph), y - (int)(ph * 60), 4 + (int)(ph * 11), C(84, 84, 88, (int)(70 * (1 - ph))));
    }
}
static void drawPlaneWreck1(int px, int py) {
    fcircle(px, py, 84, C(30, 28, 24, 70));  // выжженная земля: ореол, воронка, сажа
    fcircle(px, py, 70, C(45, 45, 45));
    fcircle(px + 4, py + 4, 54, C(32, 30, 28));
    if (gfx >= 1) {
        for (int k = 0; k < 9; k++) {  // следы сажи вокруг
            float a = k * 0.7f;
            line(px + cosf(a) * 50, py + sinf(a) * 50, px + cosf(a) * 80, py + sinf(a) * 76, 2, C(24, 22, 20, 120));
        }
        natDebris(px, py, 7, 66, 112, gfx == 2 ? 14 : 8, C(142, 144, 152));
    }
    Col hull = C(150, 150, 160), hullL = C(190, 192, 202), hullD = C(104, 104, 114);
    fellipse(px - 100, py + 12, 210, 22, C(0, 0, 0, 60));
    frect(px - 20, py - 75, 40, 150, C(125, 125, 135));  // крыло
    frect(px - 20, py - 75, 5, 150, C(160, 162, 172));
    frect(px + 15, py - 75, 5, 150, C(96, 96, 106));
    if (gfx >= 1) {
        for (int k = -60; k <= 60; k += 20) line((float)(px - 20), (float)(py + k), (float)(px + 20), (float)(py + k), 1, C(94, 94, 104));  // нервюры
        fpoly({V(px - 20.0f, py - 75.0f), V(px + 20.0f, py - 75.0f), V(px + 10.0f, py - 66.0f), V(px + 2.0f, py - 72.0f), V(px - 8.0f, py - 64.0f)}, C(30, 30, 34));  // рваный край
        fcircle(px, py - 48, 10, C(80, 82, 90));  // мотор с лопастями
        fcircle(px, py - 48, 7, C(36, 36, 42));
        line((float)(px - 12), (float)(py - 52), (float)(px + 12), (float)(py - 44), 2, C(60, 60, 66));
        line((float)(px + 3), (float)(py - 60), (float)(px - 1), (float)(py - 36), 2, C(60, 60, 66));
    }
    frect(px - 85, py - 18, 170, 36, hull);  // фюзеляж
    frect(px - 85, py - 18, 170, 7, hullL);
    frect(px - 85, py + 11, 170, 7, hullD);
    frect(px + 85, py - 12, 7, 24, hullL);  // скруглённый нос
    fcircle(px + 90, py, 6, hullD);
    if (gfx >= 1) {
        for (int k = -75; k <= 75; k += 30) line((float)(px + k), (float)(py - 18), (float)(px + k), (float)(py + 18), 1, C(104, 104, 114));  // стыки панелей
        for (int k = -80; k <= 80; k += 8) {  // заклёпки
            frect(px + k, py - 15, 1, 1, C(220, 222, 230));
            frect(px + k, py + 15, 1, 1, C(90, 90, 100));
        }
        for (int k = 0; k < 8; k++) {  // иллюминаторы, часть выбита
            frect(px - 62 + k * 14, py - 6, 8, 7, C(40, 52, 70));
            if (k % 3 != 1) frect(px - 62 + k * 14, py - 6, 3, 3, C(150, 190, 220));
            else line((float)(px - 62 + k * 14), (float)(py - 6), (float)(px - 54 + k * 14), (float)(py + 1), 1, C(150, 150, 160));
        }
        fpoly({V(px - 30.0f, py - 18.0f), V(px - 12.0f, py - 18.0f), V(px - 18.0f, py - 8.0f), V(px - 24.0f, py - 12.0f)}, C(26, 24, 24));  // пробоина с лонжеронами
        line((float)(px - 26), (float)(py - 16), (float)(px - 20), (float)(py - 8), 1, C(150, 150, 160));
        frect(px + 60, py - 18, 20, 36, C(168, 60, 52, 190));  // обгоревшая полоса
    }
    frect(px - 95, py - 35, 20, 36, C(110, 110, 120));  // хвостовое оперение
    frect(px - 95, py - 35, 4, 36, C(150, 152, 162));
    if (gfx >= 1) {
        frect(px - 95, py - 26, 20, 5, C(190, 56, 50));
        line((float)(px - 95), (float)(py - 12), (float)(px - 75), (float)(py - 12), 1, C(80, 80, 90));
    }
    natSmoke(px, py - 44, 0.0f, 3);
}
static void drawPlaneWreck2(int qx, int qy) {
    fcircle(qx, qy, 62, C(170, 180, 192));  // кратер: светлая кромка и тёмное дно
    fcircle(qx, qy, 54, C(138, 148, 160));
    fcircle(qx + 2, qy + 2, 42, C(108, 114, 124));
    if (gfx >= 1) natDebris(qx, qy, 21, 52, 96, gfx == 2 ? 12 : 7, C(190, 196, 206));
    fellipse(qx - 56, qy + 8, 124, 20, C(0, 0, 0, 56));
    frect(qx - 50, qy - 14, 100, 28, C(150, 150, 160));  // фюзеляж
    frect(qx - 50, qy - 14, 100, 5, C(184, 186, 196));
    frect(qx - 50, qy + 9, 100, 5, C(104, 104, 114));
    frect(qx - 50, qy - 18, 100, 6, C(240, 245, 250));   // белая полоса
    if (gfx >= 1) {
        frect(qx - 50, qy - 18, 100, 1, C(255, 255, 255));
        for (int k = 0; k < 6; k++) frect(qx - 36 + k * 12, qy - 17, 7, 2, C(60, 100, 170));  // надпись-перетяжка
        for (int k = -40; k <= 40; k += 20) line((float)(qx + k), (float)(qy - 12), (float)(qx + k), (float)(qy + 13), 1, C(104, 104, 114));
        for (int k = 0; k < 6; k++) {
            frect(qx - 34 + k * 12, qy - 4, 6, 6, C(44, 56, 74));
            frect(qx - 34 + k * 12, qy - 4, 2, 2, C(160, 200, 226));
        }
        fpoly({V(qx + 18.0f, qy - 14.0f), V(qx + 34.0f, qy - 14.0f), V(qx + 28.0f, qy - 4.0f), V(qx + 22.0f, qy - 8.0f)}, C(28, 26, 26));  // пробоина
    }
    fpoly({V(qx + 30.0f, qy - 14.0f), V(qx + 48.0f, qy - 74.0f), V(qx + 62.0f, qy - 74.0f), V(qx + 56.0f, qy - 14.0f)}, C(125, 125, 135));  // киль
    if (gfx >= 1) {
        fpoly({V(qx + 38.0f, qy - 44.0f), V(qx + 51.0f, qy - 70.0f), V(qx + 58.0f, qy - 70.0f), V(qx + 54.0f, qy - 44.0f)}, C(170, 58, 52));  // эмблема на киле
        fcircle(qx + 52, qy - 56, 4, C(250, 250, 250));
        line((float)(qx + 30), (float)(qy - 14), (float)(qx + 48), (float)(qy - 74), 1, C(176, 178, 188));
    }
    fpoly({V(qx + 20.0f, qy + 14.0f), V(qx + 70.0f, qy + 34.0f), V(qx + 52.0f, qy + 14.0f)}, C(110, 110, 120));  // стабилизатор
    fcircle(qx - 50, qy, 16, C(45, 45, 45));  // двигатель с лопастями
    fcircle(qx - 50, qy, 12, C(86, 88, 96));
    fcircle(qx - 50, qy, 6, C(24, 24, 28));
    if (gfx >= 1) for (int k = 0; k < 8; k++) line((float)(qx - 50), (float)qy, qx - 50 + cosf(k * 0.785f) * 12, qy + sinf(k * 0.785f) * 12, 1, C(50, 52, 60));
    natSmoke(qx - 50, qy - 10, 0.4f, 3);
}

// ---------- камни, горы, костровища, жёлуди ----------
static void drawBoulderD(int x, int y, int rr, int type, int seed, bool snow, bool grass) {
    Col body = type == 0 ? C(128, 124, 118) : (type == 1 ? C(112, 110, 108) : C(138, 130, 120));
    fellipse(x - rr + 5, y + rr / 3 - 2, 2 * rr + 6, rr, C(0, 0, 0, 62));  // тень вправо-вниз
    fellipse(x - rr, y - rr * 3 / 4, 2 * rr, (int)(rr * 1.5f), natShade(body, -34));  // тёмный бок
    fellipse(x - rr + 2, y - rr * 3 / 4 + 1, 2 * rr - 4, (int)(rr * 1.5f) - 4, body);
    fellipse(x - rr / 2, y - rr * 3 / 4 + 2, rr, rr / 2, natShade(body, 26));          // свет сверху-слева
    if (gfx >= 1) {
        fpoly({V((float)x + rr * 0.15f, y - rr * 0.7f), V((float)x + rr * 0.85f, y - rr * 0.1f), V((float)x + rr * 0.5f, y + rr * 0.55f), V((float)x + rr * 0.1f, y + rr * 0.2f)}, natShade(body, -22, 190));  // тёмная грань
        fpoly({V((float)x - rr * 0.6f, y - rr * 0.55f), V((float)x + rr * 0.1f, y - rr * 0.72f), V((float)x, y - rr * 0.3f)}, natShade(body, 40, 170));  // светлая грань
        line((float)(x - rr / 3), (float)(y - rr / 4), (float)(x + rr / 4), (float)(y + rr / 5), 1, C(70, 68, 64));
        line((float)(x + rr / 4), (float)(y + rr / 5), (float)(x + rr / 3), (float)(y + rr / 2), 1, C(70, 68, 64));
        for (int k = 0; k < 4; k++) frect(x - rr / 2 + (int)(natF(seed, k) * rr), y - rr / 2 + (int)(natF(seed, 9 + k) * rr), 2, 1, natShade(body, -50, 160));  // крапинки
        natRock(x - rr - 2, y + rr / 3, max(3, rr / 5), max(2, rr / 7), body);  // мелкие камни у подножия
        natRock(x + rr + 1, y + rr / 4, max(2, rr / 6), max(2, rr / 8), natShade(body, 10));
    }
    if (gfx == 2 && grass) {  // мох на верхушке
        fellipse(x - rr / 2, y - rr * 3 / 4 + 1, rr * 2 / 3, max(2, rr / 6), C(60, 112, 48, 210));
        fellipse(x + rr / 8, y - rr * 2 / 3, rr / 2, max(2, rr / 7), C(80, 130, 58, 200));
    }
    if (snow) {
        fellipse(x - rr * 2 / 3, y - rr * 3 / 4 - 1, rr * 5 / 4, max(3, rr / 3), C(240, 247, 252));
        fellipse(x - rr / 3, y - rr * 2 / 3, rr * 3 / 4, max(2, rr / 5), C(222, 234, 244));
    }
}
static void drawMountainD(int cx, int cy, float k) {
    int ma = (int)(270 * k), mb = (int)(190 * k), mt = (int)(240 * k);
    fellipse(cx - ma + 14, cy + mb - (int)(14 * k), 2 * ma + 30, (int)(40 * k), C(0, 0, 0, 52));  // тень у подножия
    fpoly({V(cx - ma, cy + mb), V(cx, cy - mt), V(cx + ma, cy + mb)}, C(105, 105, 118));
    if (gfx >= 1) {
        fpoly({V(cx - ma, cy + mb), V(cx, cy - mt), V(cx - (int)(ma * 0.28f), cy + mb)}, C(124, 124, 138));  // освещённый склон
        fpoly({V(cx, cy - mt), V(cx + (int)(ma * 0.12f), cy - (int)(mt * 0.2f)), V(cx + (int)(ma * 0.42f), cy + mb), V(cx + (int)(ma * 0.25f), cy + mb)}, C(88, 88, 100));  // средний гребень
    }
    fpoly({V(cx, cy - mt), V(cx + ma, cy + mb), V(cx + (int)(40 * k), cy + mb)}, C(80, 80, 92));
    if (gfx >= 1) {
        for (int j = 0; j < 9; j++) {  // каменистые прожилки склонов
            float t = 0.15f + j * 0.09f, side = (j % 2) ? 1.0f : -1.0f;
            float ex = cx + side * ma * t, ey = cy - mt + (mb + mt) * t;
            line(ex - side * ma * 0.02f, ey, ex - side * ma * 0.14f, ey + (float)mb * 0.1f, 1, C(66, 66, 80, 170));
            if (gfx == 2) line(ex - side * ma * 0.02f + 1, ey + 1, ex - side * ma * 0.1f + 1, ey + (float)mb * 0.07f, 1, C(150, 150, 164, 120));
        }
        natRock(cx - (int)(ma * 0.62f), cy + mb - (int)(6 * k), (int)(12 * k), (int)(8 * k), C(112, 110, 116));  // валуны у подножия
        natRock(cx + (int)(ma * 0.5f), cy + mb - (int)(4 * k), (int)(14 * k), (int)(9 * k), C(100, 100, 108));
    }
    float s = k;  // снежная шапка с рваным краем и тенью
    fpoly({V(cx, cy - mt), V(cx + 62 * s, cy - 120 * s), V(cx + 45 * s, cy - 110 * s), V(cx + 30 * s, cy - 124 * s), V(cx + 12 * s, cy - 106 * s),
           V(cx - 6 * s, cy - 122 * s), V(cx - 26 * s, cy - 108 * s), V(cx - 62 * s, cy - 120 * s)}, C(240, 245, 250));
    if (gfx >= 1) fpoly({V(cx, cy - mt), V(cx + 62 * s, cy - 120 * s), V(cx + 45 * s, cy - 110 * s), V(cx + 30 * s, cy - 124 * s), V(cx + 8 * s, cy - 150 * s)}, C(196, 212, 232));
}
static void drawVillagePit(int x, int y) {  // костровище посёлка: ободок из камней, угли и маленькое пламя
    if (gfx == 0) {
        fcircle(x, y, 14, C(60, 40, 25));
        fcircle(x, y, 8, C(230, 120, 20));
        return;
    }
    fellipse(x - 20, y - 8, 40, 20, C(24, 18, 14, 120));
    fcircle(x, y, 13, C(60, 44, 32));
    for (int k = 0; k < 8; k++) {
        float a = k * 0.785f;
        natRock(x + (int)(cosf(a) * 14), y + (int)(sinf(a) * 11), 4, 3, C(116 + (k % 3) * 10, 112, 108));
    }
    for (int k = 0; k < 4; k++) fcircle(x - 5 + k * 3, y + 1 + (k % 2), 2, natMix(C(110, 22, 8), C(255, 150, 40), 0.5f + 0.5f * sinf(g.t * 5 + k)));
    for (int k = -1; k <= 1; k++) {
        float H = (9 + 4 * sinf(g.t * 9 + k * 2.0f)) * (k == 0 ? 1.3f : 0.9f);
        fpoly({V(x + k * 4.0f - 3, (float)y + 1), V(x + k * 4.0f + sinf(g.t * 5 + k) * 2, y + 1 - H), V(x + k * 4.0f + 3, (float)y + 1)}, C(240, 110, 20, 230));
        fpoly({V(x + k * 4.0f - 1.5f, (float)y + 1), V(x + k * 4.0f + sinf(g.t * 5 + k), y + 1 - H * 0.6f), V(x + k * 4.0f + 1.5f, (float)y + 1)}, C(255, 210, 80));
    }
}
static void drawAcornD(int x, int y) {
    natShadowE(x + 2, y + 8, 14, 5, 50);
    fellipse(x - 5, y - 6, 10, 13, C(150, 100, 50));
    fellipse(x - 4, y - 4, 4, 8, C(196, 146, 90, 190));  // блик
    fellipse(x - 6, y - 8, 12, 7, C(100, 70, 35));       // шляпка
    if (gfx >= 1) for (int k = 0; k < 6; k++) frect(x - 5 + (k % 3) * 4, y - 7 + (k / 3) * 3, 1, 1, C(70, 48, 24));  // фактура шляпки
    frect(x - 1, y - 11, 2, 4, C(80, 55, 30));
}
static void drawPalmD(int x, int y, int seed) {
    float lean = ((seed % 7) - 3) * 5.0f;
    fellipse(x - 18, y - 3, 40, 11, C(0, 0, 0, 60));
    V top(x + lean, (float)(y - 70));
    const V tr[4] = {V((float)x, (float)y), V(x + lean * 0.3f, (float)(y - 28)), V(x + lean * 0.7f, (float)(y - 50)), top};
    polylineN(tr, 4, 6, C(120, 84, 48));
    polyline({tr[0] + V(-2, 0), tr[1] + V(-2, 0), tr[2] + V(-2, 0), tr[3] + V(-2, 0)}, 1, C(166, 124, 80));
    if (gfx >= 1) for (int k = 1; k < 9; k++) {  // кольца ствола
        float t = k / 9.0f;
        V q = V(x + lean * t * 0.9f, y - 70 * t);
        line(q.x - 3, q.y, q.x + 3, q.y + 1, 1, C(86, 58, 32));
    }
    for (int i = 0; i < 6; i++) {
        float a = i * 1.0472f + (seed % 13) * 0.1f;
        V tip = top + V(cosf(a) * 46, sinf(a) * 16 + 10 + (i % 2) * 6);
        fpoly({top, V(top.x + cosf(a) * 24, top.y + sinf(a) * 8 - 12), tip, V(top.x + cosf(a) * 24, top.y + sinf(a) * 8 + 4)}, C(40, 140, 60));
        if (gfx >= 1) {
            fpoly({top, V(top.x + cosf(a) * 24, top.y + sinf(a) * 8 + 4), tip}, C(28, 106, 46));  // нижняя половина листа темнее
            line(top.x, top.y, tip.x, tip.y, 1, C(96, 190, 110));  // жилка
        }
    }
    fcircle((int)top.x - 4, (int)top.y + 5, 4, C(110, 70, 30));
    fcircle((int)top.x + 4, (int)top.y + 6, 4, C(110, 70, 30));
    if (gfx >= 1) {
        frect((int)top.x - 6, (int)top.y + 3, 2, 2, C(176, 128, 70));
        frect((int)top.x + 2, (int)top.y + 4, 2, 2, C(176, 128, 70));
    }
}
static void drawDriftwoodD(int x, int y, int seed) {
    float a = (seed % 180) * 0.01745f;
    V d(cosf(a), sinf(a));
    natShadowE(x + 4, y + 6, 60, 10, 48);
    line(x - d.x * 26, y - d.y * 26, x + d.x * 26, y + d.y * 26, 7, C(130, 104, 78));
    line(x - d.x * 26 - 1, y - d.y * 26 - 2, x + d.x * 26 - 1, y + d.y * 26 - 2, 2, C(172, 144, 110));
    line(x - d.x * 18 + 4, y - d.y * 18 - 3, x + d.x * 10, y + d.y * 10 - 5, 3, C(160, 132, 100));
    line(x + d.x * 6, y + d.y * 6, x + d.x * 6 + 8, y + d.y * 6 - 14, 3, C(120, 95, 70));
    if (gfx >= 1) {
        for (int k = -3; k <= 3; k++) line(x + d.x * k * 7 - d.y * 3, y + d.y * k * 7 + d.x * 3, x + d.x * k * 7 + d.y * 3, y + d.y * k * 7 - d.x * 3, 1, C(86, 66, 46, 170));  // трещины-срезы
        fcircle((int)(x + d.x * 26), (int)(y + d.y * 26), 3, C(190, 160, 120));  // торец с кольцами
        fcircle((int)(x + d.x * 26), (int)(y + d.y * 26), 1, C(130, 100, 70));
    }
}

// ---------- яхта и контейнеры ----------
static void drawYachtD(int x, int y) {
    fellipse(x - 200, y + 50, 410, 34, C(210, 230, 246, 90));  // пена у ватерлинии
    fellipse(x - 190, y + 58, 396, 20, C(0, 24, 60, 70));
    fpoly({V(x - 185, y - 66), V(x + 120, y - 66), V(x + 195, y - 10), V(x + 150, y + 64), V(x - 175, y + 64)}, C(230, 232, 238));
    fpoly({V(x - 183, y + 30), V(x + 172, y + 30), V(x + 150, y + 64), V(x - 175, y + 64)}, C(40, 70, 120));
    line((float)(x - 182), (float)(y + 20), (float)(x + 176), (float)(y + 20), 3, C(190, 50, 50));  // полоса по борту
    if (gfx >= 1) {
        line((float)(x - 183), (float)(y + 31), (float)(x + 172), (float)(y + 31), 1, C(120, 150, 200));
        for (int k = 0; k < 8; k++) fellipse(x - 150 + k * 40, y + 38, 12, 8, C(150, 190, 226, 120));  // отблески на борту
    }
    frect(x - 150, y - 50, 290, 90, C(170, 135, 90));  // палуба
    if (gfx >= 1) {
        for (int k = 0; k < 10; k++) line((float)(x - 150), (float)(y - 50 + k * 9), (float)(x + 140), (float)(y - 50 + k * 9), 1, C(130, 98, 62, 160));  // доски палубы
        for (int k = -150; k <= 140; k += 20) line((float)(x + k), (float)(y - 50), (float)(x + k), (float)(y - 44), 2, C(236, 238, 244));  // стойки леера
        line((float)(x - 150), (float)(y - 46), (float)(x + 140), (float)(y - 46), 1, C(236, 238, 244));
    }
    frect(x - 70, y - 48, 110, 52, C(240, 240, 245));  // рубка
    frect(x - 70, y - 48, 110, 6, C(205, 208, 218));
    frect(x - 70, y - 4, 110, 4, C(150, 154, 166));
    for (int k = 0; k < 3; k++) {
        frect(x - 62 + k * 34, y - 40, 26, 18, C(70, 110, 150));
        if (gfx >= 1) {
            frect(x - 62 + k * 34, y - 40, 26, 2, C(40, 70, 100));
            fpoly({V(x - 58.0f + k * 34, y - 22.0f), V(x - 50.0f + k * 34, y - 40.0f), V(x - 44.0f + k * 34, y - 40.0f), V(x - 52.0f + k * 34, y - 22.0f)}, C(190, 226, 246, 130));  // блик стекла
        }
    }
    line((float)(x + 70), (float)(y - 50), (float)(x + 70), (float)(y - 150), 5, C(150, 150, 150));
    line((float)(x + 68), (float)(y - 50), (float)(x + 68), (float)(y - 150), 1, C(220, 220, 224));
    fpoly({V(x + 75, y - 145), V(x + 75, y - 70), V(x + 130, y - 82)}, C(200, 200, 205));
    if (gfx >= 1) {
        line((float)(x + 75), (float)(y - 112), (float)(x + 102), (float)(y - 78), 1, C(160, 160, 168));  // швы паруса
        line((float)(x + 75), (float)(y - 90), (float)(x + 116), (float)(y - 80), 1, C(160, 160, 168));
        line((float)(x + 70), (float)(y - 148), (float)(x + 130), (float)(y - 82), 1, C(120, 120, 126));  // ванты
        line((float)(x + 70), (float)(y - 148), (float)(x - 20), (float)(y - 46), 1, C(120, 120, 126));
        line((float)(x + 70), (float)(y - 148), (float)(x + 150), (float)(y - 20), 1, C(120, 120, 126));
    }
    fcircle(x + 100, y + 10, 18, C(120, 95, 70));  // люк с канатом
    fcircle(x + 100, y + 10, 15, C(146, 116, 84));
    if (gfx >= 1) {
        ocircle(x + 100, y + 10, 10, 2, C(210, 190, 140));
        fcircle(x + 100, y + 10, 4, C(90, 70, 48));
    }
    ocircle(x - 120, y + 12, 12, 5, C(214, 56, 50));  // спасательный круг
    if (gfx >= 1) for (int k = 0; k < 4; k++) fcircle(x - 120 + (int)(cosf(k * 1.5708f + 0.78f) * 10), y + 12 + (int)(sinf(k * 1.5708f + 0.78f) * 10), 2, C(250, 250, 250));
}
static void drawContainersD(int x0, int y0) {
    frect(x0 + 4, y0, 142, 240, C(196, 180, 132));
    if (gfx >= 1)
        for (int k = 0; k < 18; k++) fcircle(x0 + 62 + (int)(natF(5, k) * 42), y0 + 6 + (int)(natF(6, k) * 228), 1 + k % 2, C(170, 154, 108));  // следы и песок на дорожке
    const Col ca[3] = {C(170, 60, 50), C(50, 90, 150), C(60, 130, 80)};
    const Col cb[3] = {C(200, 130, 40), C(70, 130, 140), C(120, 120, 128)};
    for (int i = 0; i < 3; i++) {
        int yy = y0 + 8 + i * 76;
        for (int s = 0; s < 2; s++) {
            int xx = s == 0 ? x0 + 12 : x0 + 108, ww = s == 0 ? 44 : 40;
            Col cc = s == 0 ? ca[i] : cb[i];
            if (gfx >= 1) frect(xx + 5, yy + 6, ww, 70, C(0, 0, 0, 56));  // тень контейнера
            frect(xx, yy, ww, 70, cc);
            frect(xx, yy, ww, 3, natShade(cc, 38));
            frect(xx, yy, 3, 70, natShade(cc, 22));
            frect(xx + ww - 4, yy, 4, 70, natShade(cc, -34));
            frect(xx, yy + 66, ww, 4, natShade(cc, -52));
            for (int k = 8; k < 70; k += 10) {
                line((float)xx, (float)(yy + k), (float)(xx + ww), (float)(yy + k), 1, C(40, 40, 44));
                if (gfx >= 1) line((float)xx, (float)(yy + k + 1), (float)(xx + ww), (float)(yy + k + 1), 1, natShade(cc, 30, 110));
            }
            if (gfx >= 1) {
                for (int ca2 = 0; ca2 < 4; ca2++) frect(xx + (ca2 % 2) * (ww - 5), yy + (ca2 / 2) * 65, 5, 5, C(30, 32, 36));  // угловые фитинги
                frect(xx + ww / 2 - 6, yy + 28, 12, 3, C(240, 240, 240, 200));  // трафаретные метки
                frect(xx + ww / 2 - 6, yy + 33, 8, 2, C(240, 240, 240, 160));
                fellipse(xx + 6 + (i * 7) % 12, yy + 44, 5, 14, C(120, 60, 24, 90));  // ржавые подтёки
            }
        }
    }
}
static void drawBagD(int bx, int by) {  // мешок с вещами
    natShadowE(bx + 3, by + 16, 38, 9, 54);
    fellipse(bx - 18, by - 12, 36, 32, C(88, 56, 26));
    fellipse(bx - 17, by - 11, 34, 30, C(120, 80, 40));
    fellipse(bx - 12, by - 8, 14, 18, C(150, 106, 58, 170));  // свет слева
    if (gfx >= 1) {
        line((float)(bx - 4), (float)(by - 6), (float)(bx - 8), (float)(by + 12), 1, C(84, 54, 24, 170));  // складки
        line((float)(bx + 7), (float)(by - 4), (float)(bx + 10), (float)(by + 13), 1, C(84, 54, 24, 170));
        frect(bx - 12, by + 2, 7, 6, C(160, 126, 76));  // заплатка
        orect(bx - 12, by + 2, 7, 6, C(70, 46, 20), 1);
    }
    fpoly({V(bx - 8.0f, by - 12.0f), V(bx + 8.0f, by - 12.0f), V(bx + 5.0f, by - 20.0f), V(bx - 5.0f, by - 20.0f)}, C(104, 70, 34));  // горловина
    fcircle(bx, by - 14, 7, C(90, 60, 30));
    frect(bx - 9, by - 6, 18, 4, C(200, 160, 80));  // верёвка
    frect(bx - 9, by - 6, 18, 1, C(236, 200, 120));
}

// ---------- кот: картинка-пасхалка ----------
static void drawCatBody(int cx, int cy, int r, Col fur, Col fur2, Col pink, Col ink) {  // тело, лапы, хвост и ошейник (рисуются до головы)
    (void)pink;
    (void)ink;
    fellipse(cx - (int)(r * 0.95f), cy + (int)(r * 0.35f), (int)(r * 1.9f), (int)(r * 1.15f), natShade(fur, -22));
    fellipse(cx - (int)(r * 0.9f), cy + (int)(r * 0.38f), (int)(r * 1.8f), (int)(r * 1.08f), fur);
    fellipse(cx - (int)(r * 0.5f), cy + (int)(r * 0.6f), (int)(r * 1.0f), (int)(r * 0.8f), fur2);  // светлая грудка
    // хвост, обвитый вокруг лапок, с полосками
    vector<V> tail = {V(cx + r * 0.85f, cy + r * 1.22f), V(cx + r * 1.2f, cy + r * 1.08f), V(cx + r * 1.32f, cy + r * 0.65f), V(cx + r * 1.18f, cy + r * 0.3f)};
    polyline(tail, max(4, r / 4), fur);
    for (size_t k = 1; k < tail.size(); k++) fcircle((int)tail[k].x, (int)tail[k].y, max(2, r / 9), C(200, 110, 30));
    fcircle((int)tail.back().x, (int)tail.back().y, max(3, r / 7), fur2);
    for (int e = -1; e <= 1; e += 2) {  // передние лапки с пальчиками
        int px = cx + (int)(e * r * 0.38f), py = cy + (int)(r * 1.3f);
        fellipse(px - (int)(r * 0.2f), py - (int)(r * 0.18f), (int)(r * 0.4f), (int)(r * 0.36f), fur2);
        for (int t = -1; t <= 1; t++) line((float)(px + t * r * 0.08f), (float)(py - r * 0.02f), (float)(px + t * r * 0.08f), (float)(py + r * 0.12f), 1, natShade(fur, -50));
    }
}
static void drawCatCollar(int cx, int cy, int r) {
    polyline({V(cx - r * 0.55f, cy + r * 0.86f), V((float)cx, cy + r * 1.0f), V(cx + r * 0.55f, cy + r * 0.86f)}, max(3, r / 8), C(210, 50, 70));
    fcircle(cx, cy + (int)(r * 1.08f), max(3, r / 8), C(250, 200, 60));  // бубенчик
    fcircle(cx - 1, cy + (int)(r * 1.06f), max(1, r / 16), C(255, 245, 200));
}

static void drawBurn(int x, int y, int r) {
    int f = (int)(g.t * 12) % 3;
    fcircle(x, y - r, 9 + 2 * f, C(255, 110, 20));
    fcircle(x, y - r - 3, 4 + f, C(255, 215, 80));
    fcircle(x - 10, y - r + 6, 6, C(255, 110, 20));
    fcircle(x + 10, y - r + 6, 6, C(255, 110, 20));
}
static void hpBar(int x, int y, int w, int h, float hp, float mx, Col fill) {
    frect(x, y, w, h, C(60, 0, 0));
    frect(x, y, max(0, (int)(w * hp / mx)), h, fill);
}
// личинка мини-босса: членистое тельце с блестящей слизью, пятнами, ножками, тёмной головой, красными глазами и жвалами
static void drawLarva(const Ent& en, int x, int y) {
    V d = vlen(en.dir) > 0.01f ? vnorm(en.dir) : V(1, 0), n(-d.y, d.x), O((float)x, (float)y);
    float ph = g.t * 9 + en.p.x * 0.05f;
    float bite = en.swing > 0 ? 1.0f : 0.0f, rear = en.atk > 0 ? 1.0f : 0.0f;
    fellipse(x - 15, y + 5, 30, 8, C(0, 0, 0, 50));  // тень
    const int N = 6;
    static const float rad[N] = {5.0f, 6.4f, 6.8f, 6.4f, 5.4f, 3.6f};  // от головы к хвосту
    V seg[N];
    for (int i = 0; i < N; i++) seg[i] = O - d * (i * 6.5f - 8.0f - rear * 3.0f) + n * (sinf(ph + i * 0.9f) * 3.2f);
    for (int i = 0; i < 4; i++)  // слизь за хвостом
        fcircle((int)(seg[N - 1] - d * (4.0f + i * 5)).x, (int)(seg[N - 1] - d * (4.0f + i * 5)).y, 2, C(170, 220, 110, 90 - i * 20));
    for (int i = N - 1; i >= 1; i--) {  // тело: с хвоста к голове
        float r = rad[i];
        Col base = (i % 2) ? C(214, 226, 122) : C(196, 212, 100);
        fcircle((int)seg[i].x, (int)seg[i].y, (int)r, C(110, 130, 48));  // обводка
        fcircle((int)seg[i].x, (int)seg[i].y, (int)r - 1, base);
        V a = seg[i] - n * (r * 0.85f) - d * 1.5f, b = seg[i] + n * (r * 0.85f) - d * 1.5f;
        line(a.x, a.y, b.x, b.y, 1, C(128, 148, 56));                          // перетяжка сегмента
        fcircle((int)(seg[i] - n * (r * 0.35f)).x, (int)(seg[i] - n * (r * 0.35f)).y, 1, C(255, 255, 232, 210));  // блик слизи
        if (i >= 2 && i <= 4) fcircle((int)(seg[i] + n * (r * 0.3f)).x, (int)(seg[i] + n * (r * 0.3f)).y, 1, C(86, 108, 36));  // пятна
        if (i >= 1 && i <= 4)
            for (int sgn = -1; sgn <= 1; sgn += 2) {  // ножки семенят
                float sw = sinf(ph * 1.3f + i + sgn) * 2.0f;
                V l0 = seg[i] + n * (sgn * r * 0.8f), l1 = l0 + n * (sgn * 3.0f) + d * sw;
                line(l0.x, l0.y, l1.x, l1.y, 1, C(120, 140, 52));
            }
    }
    V h = seg[0] + d * 2.0f;  // голова
    fcircle((int)h.x, (int)h.y, 6, C(96, 50, 20));
    fcircle((int)h.x, (int)h.y, 5, C(190, 100, 40));
    fcircle((int)(h - d * 1.0f).x, (int)(h - d * 1.0f).y, 3, C(214, 130, 60));
    for (int sgn = -1; sgn <= 1; sgn += 2) {
        V e = h + d * 2.0f + n * (sgn * 2.8f);
        fcircle((int)e.x, (int)e.y, 2, C(255, 50, 40));
        fcircle((int)e.x, (int)e.y, 1, C(255, 230, 200));
        V an = h + n * (sgn * 3.0f) + d * 3.0f;  // усики
        line(an.x, an.y, an.x + d.x * 5 + n.x * sgn * 3.0f, an.y + d.y * 5 + n.y * sgn * 3.0f, 1, C(80, 50, 30));
        V m0 = h + d * 5.0f + n * (sgn * 1.5f), m1 = h + d * (8.0f + 2 * bite) + n * (sgn * (3.2f + 3.5f * bite));  // жвалы раскрываются при укусе
        line(m0.x, m0.y, m1.x, m1.y, 2, C(50, 26, 18));
    }
    if (en.hp < en.mx) hpBar(x - 12, y - 18, 24, 4, en.hp, en.mx, C(0, 220, 0));
}
static void drawEnemy(const Ent& en, V cam) {
    int x = (int)(en.p.x - cam.x), y = (int)(en.p.y - cam.y);
    if (x < -90 || x > W + 90 || y < -90 || y > H + 90) return;
    if (en.kind == K_LARVA) {
        drawLarva(en, x, y);
        return;
    }
    float wu = en.atk > 0 ? 1.0f - en.atk / max(0.01f, en.atk_w) : 0.0f;  // замах 0..1
    float sw = en.swing > 0 ? 1.0f - en.swing / 0.22f : -1.0f;              // удар 0..1
    V ad = vlen(en.atk_dir) > 0.01f ? vnorm(en.atk_dir) : V(1, 0), nn(-ad.y, ad.x), B((float)x, (float)y);
    auto outc = [](float k) { k = clampf(k, 0.0f, 1.0f); return 1 - (1 - k) * (1 - k) * (1 - k); };
    if (en.kind == K_MINI) {
        if (en.tele > 0) {  // прицеливание тарана: красная полоса вдоль рывка
            float k = 1 - en.tele / 0.55f;
            line(x, y, x + ad.x * 430, y + ad.y * 430, 3 + (int)(5 * k), C(255, 60, 40, 50 + (int)(110 * k)));
        }
        if (en.dash > 0)  // таран: смазанные следы позади
            for (int j = 1; j <= 5; j++) fcircle((int)(x - ad.x * j * 16), (int)(y - ad.y * j * 16), 24 - j * 2, C(120, 60, 160, 90 - j * 15));
        if (en.atk > 0) ocircle(x, y, max(2, (int)(96 * wu)), 3, C(255, 60, 40, 150));  // зона удара растёт
        int sq = en.tele > 0 ? 5 : 0, pulse = en.spawn_t > 0 ? (int)(sinf(g.t * 30) * 3) : 0;
        V f1 = B + V(-30, 6), f2 = B + V(30, 6);  // кулаки: замах поднимает их над головой, удар бросает вперёд
        if (en.atk > 0) {
            f1 = B + V(-26, -34 * wu);
            f2 = B + V(26, -34 * wu);
        } else if (sw >= 0) {
            f1 = B + ad * (22 + 44 * outc(sw)) - nn * 14;
            f2 = B + ad * (22 + 44 * outc(sw)) + nn * 14;
        }
        line(x - 22, y + 4, (int)f1.x, (int)f1.y, 8, C(60, 20, 84));
        line(x + 22, y + 4, (int)f2.x, (int)f2.y, 8, C(60, 20, 84));
        fcircle((int)f1.x, (int)f1.y, 11, C(70, 25, 100));
        fcircle((int)f2.x, (int)f2.y, 11, C(70, 25, 100));
        fpoly({V(x - 14, y - 20 + sq), V(x - 22, y - 42 + sq), V(x - 6, y - 24 + sq)}, C(220, 210, 190));
        fpoly({V(x + 14, y - 20 + sq), V(x + 22, y - 42 + sq), V(x + 6, y - 24 + sq)}, C(220, 210, 190));
        fcircle(x, y + sq, 26 + pulse, C(95, 50, 130));
        if (en.spawn_t > 0)  // из спины лезут личинки
            for (int k = -1; k <= 1; k++) fcircle(x + k * 12, y - 22 + sq - (int)(4 * sinf(g.t * 14 + k)), 5, C(170, 220, 100));
        fcircle(x - 9, y - 6 + sq, 4, C(255, 60, 40));
        fcircle(x + 9, y - 6 + sq, 4, C(255, 60, 40));
        line(x - 10, y + 10 + sq, x + 10, y + 10 + sq, 3, C(20, 0, 0));
        if (sw >= 0) ocircle((int)(B.x + ad.x * 54), (int)(B.y + ad.y * 54), 18 + (int)(44 * sw), 4, C(255, 210, 150, (int)(210 * (1 - sw))));  // ударная вспышка
        hpBar(x - 25, y - 52, 50, 6, en.hp, en.mx, C(230, 80, 20));
        return;
    }
    if (en.kind == K_BOSS) {
        float bw = en.wave >= 0 ? en.wave / 0.55f : -1.0f;
        float swb = en.swing > 0 ? 1.0f - en.swing / 0.28f : -1.0f, wub = en.atk > 0 ? 1.0f - en.atk / max(0.01f, en.atk_w) : 0.0f;
        if (en.atk > 0) {  // красный сектор перед боссом: сюда прилетит удар
            fpoly({B, B + vrot(ad, -34) * 160, B + vrot(ad, -12) * 170, B + vrot(ad, 12) * 170, B + vrot(ad, 34) * 160}, C(255, 50, 40, 40 + (int)(90 * wub)));
            ocircle((int)(B.x + ad.x * 85), (int)(B.y + ad.y * 85), max(2, (int)(135 * wub)), 3, C(255, 90, 60, 160));
        }
        if (en.tele > 0) line(x, y, x + (int)(en.dir.x * 460), y + (int)(en.dir.y * 460), 6, C(255, 60, 40, 60 + (int)(120 * (1 - en.tele / 0.6f))));  // линия будущего рывка
        if (en.slam > 0) {
            fcircle(x, y, max(1, (int)(190 * (1.0f - en.slam))), C(120, 25, 25));
            ocircle(x, y, 190, 4, C(230, 60, 50));
        }
        if (en.flash > 0) ocircle(x, y, 200, 8, C(255, 230, 200));
        if (bw >= 0) {  // ударная волна: расходящееся кольцо, трещины в земле и пыль
            int wx = (int)(en.waveP.x - cam.x), wy = (int)(en.waveP.y - cam.y), r = (int)(en.waveR * (0.15f + 0.85f * bw));
            ocircle(wx, wy, r, max(2, 11 - (int)(9 * bw)), C(255, 224, 170, (int)(230 * (1 - bw))));
            ocircle(wx, wy, max(2, (int)(r * 0.82f)), max(1, 5 - (int)(4 * bw)), C(255, 120, 70, (int)(170 * (1 - bw))));
            for (int i = 0; i < 10; i++) {
                V dv = vrot(V(1, 0), i * 36.0f + 9.0f);
                line(wx + dv.x * r * 0.35f, wy + dv.y * r * 0.35f, wx + dv.x * r * 0.92f, wy + dv.y * r * 0.92f, 2, C(40, 20, 16, (int)(220 * (1 - bw))));
            }
        }
        Col col = en.ch > 0 ? C(205, 70, 20) : (en.hp < en.mx * 0.5f ? C(150, 30, 70) : C(110, 25, 40));
        for (int k = -1; k <= 1; k += 2) {  // руки: замах — кулак над головой, удар — вперёд по направлению атаки
            V sh(x + k * 40.0f, (float)y), fist(x + k * 70.0f, y + 34.0f);
            if (en.slam > 0) fist = V(x + k * 38.0f, y - 56.0f - 14 * (1.0f - en.slam));
            else if (en.atk > 0 && k == 1) fist = V(x + 36.0f - ad.x * 22 * wub, y - 62.0f * wub - 10);
            else if (swb >= 0 && k == 1) fist = B + ad * (36 + 70 * outc(swb));
            line((int)sh.x, (int)sh.y, (int)fist.x, (int)fist.y, 9, C(90, 25, 40));
            fcircle((int)fist.x, (int)fist.y, (en.atk > 0 || swb >= 0) && k == 1 ? 21 : 18, C(60, 15, 25));
        }
        line(x - 24, y - 36, x - 40, y - 64, 6, C(230, 220, 200));
        line(x + 24, y - 36, x + 40, y - 64, 6, C(230, 220, 200));
        fcircle(x, y, 44, col);
        fcircle(x - 15, y - 12, 6, C(255, 230, 0));
        fcircle(x + 15, y - 12, 6, C(255, 230, 0));
        line(x - 16, y + 16, x + 16, y + 16, 5, C(20, 0, 0));
        if (en.ch <= 0 && en.slam <= 0 && en.atk <= 0 && en.cd < 0.6f) ocircle(x, y, 54, 3, C(255, 255, 255));
        return;
    }
    if (en.kind == K_MUTANT) {
        V c1 = B + V(-17, 4), c2 = B + V(17, 4);  // когтистые руки: замах — разводит назад, удар — полоснуть вперёд
        if (en.atk > 0) {
            c1 = B - ad * (8 + 8 * wu) - nn * (14 + 4 * wu);
            c2 = B - ad * (8 + 8 * wu) + nn * (14 + 4 * wu);
            fpoly({B, B + vrot(ad, -32) * 66, B + vrot(ad, 32) * 66}, C(255, 70, 40, 35 + (int)(70 * wu)));  // предупреждение
        } else if (sw >= 0) {
            c1 = B + ad * (14 + 26 * outc(sw)) - nn * 12;
            c2 = B + ad * (14 + 26 * outc(sw)) + nn * 12;
            for (int j = -1; j <= 1; j++) {  // три росчерка когтей
                V a0 = vrot(ad, j * 18.0f - 40 + 80 * sw);
                line((int)(B.x + a0.x * 20), (int)(B.y + a0.y * 20), (int)(B.x + a0.x * 56), (int)(B.y + a0.y * 56), 2, C(255, 120, 90, (int)(220 * (1 - sw * 0.6f))));
            }
        }
        line(x, y, (int)c1.x, (int)c1.y, 5, C(90, 30, 120));
        line(x, y, (int)c2.x, (int)c2.y, 5, C(90, 30, 120));
        fcircle((int)c1.x, (int)c1.y, 8, C(110, 40, 140));
        fcircle((int)c2.x, (int)c2.y, 8, C(110, 40, 140));
        for (int j = -1; j <= 1; j++) {  // когти
            line((int)c1.x, (int)c1.y, (int)(c1.x + ad.x * 8 + nn.x * j * 3), (int)(c1.y + ad.y * 8 + nn.y * j * 3), 1, C(235, 230, 210));
            line((int)c2.x, (int)c2.y, (int)(c2.x + ad.x * 8 + nn.x * j * 3), (int)(c2.y + ad.y * 8 + nn.y * j * 3), 1, C(235, 230, 210));
        }
        fcircle(x, y, 18, C(60, 130, 60));
        fcircle(x - 6, y - 5, 3, C(255, 230, 0));
        fcircle(x + 6, y - 5, 3, C(255, 230, 0));
    } else {  // абориген с копьём: замах назад и выпад вперёд
        fcircle(x, y, en.night ? 16 : 14, en.night ? C(190, 50, 30) : C(150, 40, 30));
        if (en.atk > 0 || sw >= 0) {
            float ext = en.atk > 0 ? -6 - 12 * wu : -18 + 58 * min(1.0f, sw * 1.6f);
            V A = B + ad * ext + nn * 7, tip = A + ad * 30;
            if (en.atk > 0) fpoly({B, B + vrot(ad, -26) * 58, B + vrot(ad, 26) * 58}, C(255, 70, 40, 35 + (int)(70 * wu)));  // предупреждение
            line((int)(A.x - ad.x * 12), (int)(A.y - ad.y * 12), (int)tip.x, (int)tip.y, 3, C(120, 90, 50));
            fpoly({tip + ad * 9, tip + nn * 3, tip - nn * 3}, C(200, 206, 214));
            fcircle((int)(A.x + ad.x * 2), (int)(A.y + ad.y * 2), 3, C(236, 200, 160));
            if (sw >= 0) {
                for (int j = 1; j <= 3; j++) line((int)(tip.x - ad.x * 8 * j + nn.x * 4), (int)(tip.y - ad.y * 8 * j + nn.y * 4), (int)(tip.x - ad.x * (8 * j + 10) + nn.x * 4), (int)(tip.y - ad.y * (8 * j + 10) + nn.y * 4), 1, C(255, 255, 255, 150 - j * 35));
            }
        } else {
            line(x + 12, y + 16, x + 12, y - 18, 3, C(120, 90, 50));
        }
        fcircle(x - 4, y - 3, 2, C(240, 230, 200));
        fcircle(x + 4, y - 3, 2, C(240, 230, 200));
    }
    if (en.hp < en.mx) hpBar(x - 16, y - 28, 32, 5, en.hp, en.mx, C(0, 220, 0));
}
static void drawAnimal(const Ent& a, V cam) {
    int x = (int)(a.p.x - cam.x), y = (int)(a.p.y - cam.y);
    if (x < -60 || x > W + 60 || y < -60 || y > H + 60) return;
    if (a.kind == K_RABBIT) {  // заяц: пушистое тело, длинные уши с розовой серединой, подпрыгивает при движении
        int sg = a.dir.x >= 0 ? 1 : -1;
        float hopK = vlen(a.dir) > 0.1f ? 4.0f : 0.0f;
        int yy = y - (int)(fabsf(sinf(g.t * 7 + a.p.x * 0.07f)) * hopK);
        fellipse(x - 11, y + 7, 22, 6, C(0, 0, 0, 50));
        fcircle(x - sg * 12, yy - 1, 4, C(250, 250, 250));                                  // хвостик-помпон
        fellipse(x - 12, yy - 8, 24, 15, C(232, 228, 222));                                 // тело
        fellipse(x - 10, yy - 9, 20, 6, C(210, 204, 196));                                  // тёмная спинка
        fcircle(x - sg * 5, yy, 6, C(224, 220, 214));                                       // бедро
        fellipse(x - sg * 5 - (sg > 0 ? 2 : 10), yy + 3, 12, 5, C(200, 194, 188));          // задняя лапа
        frect(x + sg * 7 - 1, yy + 1, 3, 6, C(214, 208, 200));                              // передняя лапка
        fcircle(x + sg * 10, yy - 6, 6, C(240, 236, 230));                                  // голова
        fpoly({V(x + sg * 6.0f, yy - 10.0f), V(x + sg * 3.0f, yy - 25.0f), V(x + sg * 9.0f, yy - 11.0f)}, C(232, 228, 222));    // ухо
        fpoly({V(x + sg * 6.2f, yy - 12.0f), V(x + sg * 4.4f, yy - 22.0f), V(x + sg * 8.0f, yy - 12.0f)}, C(246, 176, 186));
        fpoly({V(x + sg * 10.0f, yy - 11.0f), V(x + sg * 12.0f, yy - 24.0f), V(x + sg * 13.0f, yy - 10.0f)}, C(226, 222, 216));  // второе ухо
        fpoly({V(x + sg * 10.6f, yy - 12.0f), V(x + sg * 12.0f, yy - 21.0f), V(x + sg * 12.4f, yy - 11.0f)}, C(240, 170, 180));
        fcircle(x + sg * 12, yy - 7, 2, C(30, 24, 30));                                     // глаз
        fcircle(x + sg * 12, yy - 8, 1, C(255, 255, 255));
        fcircle(x + sg * 16, yy - 4, 1, C(240, 140, 160));                                  // носик
        line(x + sg * 15.0f, yy - 4.0f, x + sg * 22.0f, yy - 6.0f, 1, C(210, 205, 200));    // усы
        line(x + sg * 15.0f, yy - 3.0f, x + sg * 22.0f, yy - 2.0f, 1, C(210, 205, 200));
    } else if (a.kind == K_DEER) {  // олень: пятнистая шкура, шея с головой, ветвистые рога, шагающие ноги
        int sg = a.dir.x >= 0 ? 1 : -1;
        float stride = sinf(g.t * 5 + a.p.x * 0.05f) * (vlen(a.dir) > 0.1f ? 4.0f : 1.0f);
        fellipse(x - 26, y + 18, 52, 8, C(0, 0, 0, 50));
        for (int i = 0; i < 4; i++) {  // ноги: бедро, голень и тёмное копыто
            float lx = x + sg * (i < 2 ? -16.0f + i * 6 : 10.0f + (i - 2) * 6), sw2 = stride * (i % 2 ? 1 : -1);
            line(lx, y + 4, lx + sw2 * 0.6f, y + 14, 4, i % 2 ? C(128, 86, 46) : C(150, 102, 56));
            line(lx + sw2 * 0.6f, y + 14, lx + sw2, y + 23, 3, C(116, 78, 42));
            frect((int)(lx + sw2) - 2, y + 22, 5, 3, C(40, 30, 24));
        }
        fellipse(x - 23, y - 13, 46, 24, C(160, 110, 62));                                  // туловище
        fellipse(x - 20, y - 14, 40, 9, C(138, 92, 48));                                    // тёмная спина
        fellipse(x - 19, y - 3, 38, 10, C(212, 178, 128));                                  // светлое брюхо
        for (int k = 0; k < 9; k++) fcircle(x - 16 + (k * 7) % 34, y - 10 + (k * 5) % 7, 1, C(244, 230, 196));  // белые пятна
        fpoly({V(x - sg * 21.0f, y - 14.0f), V(x - sg * 31.0f, y - 17.0f), V(x - sg * 23.0f, y - 5.0f)}, C(248, 244, 236));  // белый хвост
        fpoly({V(x + sg * 14.0f, y - 16.0f), V(x + sg * 22.0f, y - 34.0f), V(x + sg * 29.0f, y - 30.0f), V(x + sg * 21.0f, y - 7.0f)}, C(160, 110, 62));  // шея
        fellipse(x + sg * 27 - 10, y - 40, 20, 12, C(166, 116, 66));                        // голова
        fellipse(x + sg * 35 - 6, y - 37, 13, 8, C(196, 148, 98));                          // морда
        fcircle(x + sg * 41, y - 35, 2, C(20, 16, 16));                                     // нос
        fcircle(x + sg * 31, y - 41, 2, C(18, 14, 14));                                     // глаз
        fcircle(x + sg * 31 - 1, y - 42, 1, C(255, 255, 255));
        fpoly({V(x + sg * 23.0f, y - 42.0f), V(x + sg * 17.0f, y - 52.0f), V(x + sg * 27.0f, y - 45.0f)}, C(160, 110, 62));   // ухо
        fpoly({V(x + sg * 23.5f, y - 43.0f), V(x + sg * 19.0f, y - 50.0f), V(x + sg * 26.0f, y - 45.0f)}, C(236, 176, 170));
        for (int ant = 0; ant < 2; ant++) {  // ветвистые рога
            float ox = sg * (26 + ant * 5.0f);
            Col ac = ant ? C(196, 172, 120) : C(228, 208, 154);
            line(x + ox, y - 44, x + ox - sg * 3, y - 55, 3, ac);
            line(x + ox - sg * 3, y - 55, x + ox - sg * 1, y - 65, 3, ac);
            line(x + ox - sg * 1, y - 65, x + ox + sg * 4, y - 72, 2, ac);
            line(x + ox - sg * 3, y - 55, x + ox - sg * 11, y - 60, 2, ac);
            line(x + ox - sg * 1, y - 65, x + ox - sg * 8, y - 69, 2, ac);
            line(x + ox - sg * 1, y - 65, x + ox + sg * 8, y - 64, 2, ac);
        }
    } else if (a.kind == K_TURTLE) {
        drawTurtleD(x, y, a.dir.x >= 0 ? 1 : -1, vlen(a.dir) > 0.1f, a.var * 17 + 3);
    } else if (a.kind == K_RACCOON) {
        drawRaccoonD(x, y, a.dir.x >= 0 ? 1 : -1, vlen(a.dir) > 0.1f, a.var * 17 + 5);
    } else if (a.kind == K_BIRD) {
        drawBirdD(x, y, a.dir.x >= 0 ? 1 : -1, a.fly, a.lake, a.var * 17 + 7);
    } else if (a.kind == K_LIZARD) {
        drawLizardD(x, y, a.dir.x >= 0 ? 1 : -1, vlen(a.dir) > 0.1f, a.var * 17 + 11);
    } else {
        drawFishD(x, y, a.dir.x >= 0 ? 1 : -1, a.var, a.var * 17 + 13);
    }
    if (a.hp < a.mx) hpBar(x - 14, y - 34, 28, 4, a.hp, a.mx, C(0, 220, 0));
}
// акула сверху: обтекаемое тело с тёмной спиной, плавники, взмахи хвоста, жабры, глаза, пена за кормой
static void drawSharkShape(int x, int y, float angDeg, float swish, bool dead) {
    auto R = [&](float px, float py) {
        V v = vrot(V(px, py), angDeg);
        return V(x + v.x, y + v.y);
    };
    V root = R(-36, 0);
    auto Tl = [&](float px, float py) {  // хвост качается вокруг основания
        V v = vrot(vrot(V(px + 36, py), swish), angDeg);
        return V(root.x + v.x, root.y + v.y);
    };
    Col side = dead ? C(150, 160, 170) : C(112, 128, 144), back = dead ? C(118, 128, 138) : C(78, 92, 108), fin = dead ? C(88, 98, 108) : C(60, 72, 88);
    if (!dead) {  // след на воде
        for (int j = 0; j < 3; j++) {
            V a = R(-46.0f - j * 11, -9.0f - j * 3.0f), b = R(-56.0f - j * 11, -4.0f - j * 3.0f), c2 = R(-46.0f - j * 11, 9.0f + j * 3.0f), d = R(-56.0f - j * 11, 4.0f + j * 3.0f);
            line(a.x, a.y, b.x, b.y, 2, C(255, 255, 255, 120 - j * 30));
            line(c2.x, c2.y, d.x, d.y, 2, C(255, 255, 255, 120 - j * 30));
        }
        V n1 = R(50, -5), n2 = R(38, -17), n3 = R(50, 5), n4 = R(38, 17);
        line(n1.x, n1.y, n2.x, n2.y, 2, C(255, 255, 255, 110));
        line(n3.x, n3.y, n4.x, n4.y, 2, C(255, 255, 255, 110));
    }
    fpoly({Tl(-34, -3), Tl(-62, -26), Tl(-49, -4)}, fin);                                    // хвост: верхняя доля
    fpoly({Tl(-34, 3), Tl(-54, 21), Tl(-47, 3)}, fin);                                       // нижняя доля
    fpoly({R(16, -11), R(1, -35), R(-7, -31), R(2, -12)}, fin);                              // грудные плавники
    fpoly({R(16, 11), R(1, 35), R(-7, 31), R(2, 12)}, fin);
    fpoly({R(-14, -11), R(-24, -21), R(-23, -11)}, fin);                                     // брюшные плавники
    fpoly({R(-14, 11), R(-24, 21), R(-23, 11)}, fin);
    fpoly({R(52, 0), R(46, -6), R(32, -11.5f), R(10, -14.5f), R(-12, -12.5f), R(-34, -5), R(-38, 0), R(-34, 5), R(-12, 12.5f), R(10, 14.5f), R(32, 11.5f), R(46, 6)}, side);  // тело
    fpoly({R(47, 0), R(30, -7), R(8, -9.5f), R(-14, -8), R(-32, -3), R(-32, 3), R(-14, 8), R(8, 9.5f), R(30, 7)}, back);                                                  // тёмная спина
    fpoly({R(6, -2), R(-14, 0), R(6, 2)}, fin);                                              // спинной плавник
    V nose = R(52, 0);
    for (int i = 0; i < 3; i++) {  // жаберные щели
        V a = R(26.0f - i * 4, -8), b = R(25.0f - i * 4, -11.5f), c2 = R(26.0f - i * 4, 8), d = R(25.0f - i * 4, 11.5f);
        line(a.x, a.y, b.x, b.y, 1, C(40, 48, 58));
        line(c2.x, c2.y, d.x, d.y, 1, C(40, 48, 58));
    }
    if (dead) {
        V e1 = R(40, -5), e2 = R(40, 5);
        for (V e : {e1, e2}) {
            line(e.x - 3, e.y - 3, e.x + 3, e.y + 3, 2, C(30, 30, 36));
            line(e.x - 3, e.y + 3, e.x + 3, e.y - 3, 2, C(30, 30, 36));
        }
        fpoly({R(52, -1), R(40, -4), R(40, 4), R(52, 1)}, C(120, 20, 24));  // приоткрытая пасть
        for (int i = 0; i < 4; i++) fpoly({R(50.0f - i * 3, -1), R(49.0f - i * 3, 1), R(48.0f - i * 3, -2)}, C(238, 238, 232));
    } else {
        for (float sgn : {-1.0f, 1.0f}) {
            V e = R(40, 5 * sgn);
            fcircle((int)e.x, (int)e.y, 2, C(12, 12, 16));
            fcircle((int)e.x - 1, (int)e.y - 1, 1, C(255, 255, 255));
        }
        V n1 = R(49, -2), n2 = R(49, 2);
        fcircle((int)n1.x, (int)n1.y, 1, C(30, 36, 44));
        fcircle((int)n2.x, (int)n2.y, 1, C(30, 36, 44));
    }
    (void)nose;
}
static void drawShark(const Ent& s, V cam) {
    int x = (int)(s.p.x - cam.x), y = (int)(s.p.y - cam.y);
    if (x < -90 || x > W + 90 || y < -90 || y > H + 90) return;
    float ang = vlen(s.dir) > 0.01f ? atan2f(s.dir.y, s.dir.x) * 57.29578f : 0.0f;
    drawSharkShape(x, y, ang, sinf(g.t * 5 + s.p.x * 0.03f) * 14.0f, false);
}
// береговая хижина на сваях: помост над водой, стены из досок, крыша из пальмовых листьев, лесенка
static void drawStiltHut(int x, int y, bool looted) { drawStiltHutD(x, y, looted); }
static void drawHut(const Hut& h, V cam) {
    int x = (int)(h.p.x - cam.x), y = (int)(h.p.y - cam.y);
    if (x < -80 || x > W + 80 || y < -90 || y > H + 80) return;
    if (h.coastal) {
        drawStiltHut(x, y, h.looted);
        return;
    }
    drawHutD(x, y, h.looted);
}
// ---------- меню, настройки, справка ----------
struct MItem {
    string key;
    Rc r;
};
static vector<MItem> menuItems() {
    vector<string> keys;
    if (started) {
        keys.push_back("continue");
        keys.push_back("new");
    } else {
        keys.push_back("play");
    }
    keys.push_back("howto");
    keys.push_back("ach");
    keys.push_back("settings");
    keys.push_back("quit");
    int bw = (int)(W * 0.62f), bh = (int)(H * 0.075f), x = (W - bw) / 2, y0 = (int)(H * 0.38f), gap = (int)(bh * 1.3f);
    vector<MItem> r;
    for (size_t i = 0; i < keys.size(); i++) r.push_back({keys[i], {x, y0 + (int)i * gap, bw, bh}});
    return r;
}
static void drawMenu() {
    frect(0, 0, W + 500, H + 500, C(8, 14, 30));
    fcircle((int)(W * 0.8f), (int)(H * 0.1f), (int)(S * 0.45f), C(235, 235, 210));
    int base = (int)(H * 0.8f);
    for (int i = 0; i < 14; i++) {
        int tx = (int)(W * (i + 0.5f) / 14);
        int th = (int)(H * 0.04f + H * 0.012f * ((i * 7) % 5));
        frect(tx - 8, base - 20, 16, 60, C(40, 28, 18));
        fpoly({V(tx - 55, base), V(tx, base - 2 * th), V(tx + 55, base)}, C(12, 45, 25));
    }
    frect(0, base + 30, W + 500, H + 500, C(10, 28, 18));
    textC(fhuge, T("title"), C(235, 235, 210), W / 2.0f, H * 0.17f);
    textC(fnorm, T("subtitle"), C(150, 190, 160), W / 2.0f, H * 0.17f + fhuge.h);
    for (auto& m : menuItems()) {
        frect(m.r.x, m.r.y, m.r.w, m.r.h, C(35, 70, 55));
        orect(m.r.x, m.r.y, m.r.w, m.r.h, C(150, 210, 170), 4);
        textC(fbig, T(m.key.c_str()), C(240, 245, 240), m.r.x + m.r.w / 2.0f, m.r.y + m.r.h / 2.0f);
    }
}
static const Pr GFX_NAMES[3] = {{"Низкая", "Low"}, {"Средняя", "Medium"}, {"Высокая", "High"}};
static const Pr UI_NAMES[3] = {{"Малый", "Small"}, {"Средний", "Medium"}, {"Большой", "Large"}};
static vector<MItem> settingsItems() {
    vector<string> keys;
    if (CYR) keys.push_back("lang");
    if (SND_OK) {
        keys.push_back("sound");
        keys.push_back("music");
        keys.push_back("sfx");
    }
    for (const char* k : {"gfx", "ui", "fps", "back"}) keys.push_back(k);
    int bw = (int)(W * 0.8f), bh = (int)(H * 0.062f), x = (W - bw) / 2, y0 = (int)(H * 0.17f), gap = (int)(bh * 1.22f);
    vector<MItem> r;
    for (size_t i = 0; i < keys.size(); i++) r.push_back({keys[i], {x, y0 + (int)i * gap, bw, bh}});
    return r;
}
static string settingLabel(const string& k) {
    if (k == "lang") return T("lang");
    if (k == "sound") return sound_on ? T("sound_on") : T("sound_off");
    if (k == "music") return fmt(T("music"), music_vol);
    if (k == "sfx") return fmt(T("sfx"), sfx_vol);
    if (k == "gfx") return fmt(T("gfx"), L(GFX_NAMES[gfx]));
    if (k == "ui") return fmt(T("ui"), L(UI_NAMES[ui_size]));
    if (k == "fps") return show_fps ? T("fps_on") : T("fps_off");
    return T("back");
}
static void fitText(const string& label, const Rc& r, Col c) {
    Font* fs[3] = {&fbig, &fnorm, &fsmall};
    Font* use = fs[2];
    for (int i = 0; i < 3; i++)
        if (textW(*fs[i], label) <= r.w - 30) {
            use = fs[i];
            break;
        }
    textC(*use, label, c, r.x + r.w / 2.0f, r.y + r.h / 2.0f);
}
static void drawSettings() {
    frect(0, 0, W + 500, H + 500, C(8, 14, 30));
    textC(fbig, T("settings"), C(235, 235, 210), W / 2.0f, H * 0.07f);
    textC(fsmall, T("gfx_hint"), C(150, 190, 160), W / 2.0f, H * 0.115f);
    for (auto& m : settingsItems()) {
        frect(m.r.x, m.r.y, m.r.w, m.r.h, C(35, 70, 55));
        orect(m.r.x, m.r.y, m.r.w, m.r.h, C(150, 210, 170), 4);
        fitText(settingLabel(m.key), m.r, C(240, 245, 240));
        if (m.key == "music" || m.key == "sfx") {
            textC(fbig, "-", C(255, 230, 150), m.r.x + m.r.w / 12.0f, m.r.y + m.r.h / 2.0f);
            textC(fbig, "+", C(255, 230, 150), m.r.x + m.r.w - m.r.w / 12.0f, m.r.y + m.r.h / 2.0f);
        }
    }
    textC(fsmall, T("set_tip"), C(150, 190, 160), W / 2.0f, H * 0.95f);
}
// фонарик, повёрнутый вправо (значок)
static void drawFlashlightIcon(int cx, int cy, int s) {
    frect(cx - s, cy - s / 4, s * 3 / 2, s / 2, C(70, 74, 84));
    frect(cx - s, cy - s / 4, s / 3, s / 2, C(40, 42, 50));
    fpoly({V((float)(cx + s / 2), (float)(cy - s / 4)), V((float)(cx + s), (float)(cy - s * 2 / 5)), V((float)(cx + s), (float)(cy + s * 2 / 5)), V((float)(cx + s / 2), (float)(cy + s / 4))}, C(95, 100, 112));
    frect(cx + s, cy - s * 2 / 5, max(2, s / 8), s * 4 / 5, C(255, 240, 170));
    frect(cx - s / 4, cy - s / 3, max(2, s / 5), max(2, s / 12), C(220, 60, 50));
}
// жуткий декор пещер: череп, мёртвое тело, груда камней (не мешают проходу)
static void drawCaveDecoAt(int type, int x, int y, int seed) {
    if (x < -60 || x > W + 60 || y < -60 || y > H + 60) return;
    if (type == 0) {  // череп
        fellipse(x - 11, y + 5, 22, 7, C(0, 0, 0, 70));
        fcircle(x, y, 9, C(214, 208, 190));
        frect(x - 5, y + 6, 10, 6, C(214, 208, 190));
        fcircle(x - 3, y - 1, 2, C(25, 20, 25));
        fcircle(x + 3, y - 1, 2, C(25, 20, 25));
        fpoly({V((float)x, (float)(y + 2)), V((float)(x - 1.5f), (float)(y + 5)), V((float)(x + 1.5f), (float)(y + 5))}, C(40, 30, 30));
        for (int tx : {-3, 0, 3}) line((float)(x + tx), (float)(y + 8), (float)(x + tx), (float)(y + 11), 1, C(120, 115, 105));
    } else if (type == 1) {  // мёртвое тело
        float ca = cosf(seed * 0.0174533f), sa = sinf(seed * 0.0174533f);
        auto P = [&](float dx, float dy) { return V(x + dx * ca - dy * sa, y + dx * sa + dy * ca); };
        fellipse(x - 34, y - 14, 68, 30, C(90, 10, 14, 130));
        V a0 = P(-16, 0), a1 = P(14, 0);
        line(a0.x, a0.y, a1.x, a1.y, 13, C(88, 70, 52));
        V l1 = P(-34, -6), l2 = P(-34, 7), r1 = P(-6, -14), r2 = P(-8, 14);
        line(a0.x, a0.y, l1.x, l1.y, 5, C(70, 58, 46));
        line(a0.x, a0.y, l2.x, l2.y, 5, C(70, 58, 46));
        line(P(4, -4).x, P(4, -4).y, r1.x, r1.y, 4, C(190, 165, 140));
        line(P(4, 4).x, P(4, 4).y, r2.x, r2.y, 4, C(190, 165, 140));
        V h = P(22, 0);
        fcircle((int)h.x, (int)h.y, 8, C(200, 175, 150));
        fcircle((int)P(24, -3).x, (int)P(24, -3).y, 1, C(30, 20, 20));
        fcircle((int)P(24, 3).x, (int)P(24, 3).y, 1, C(30, 20, 20));
    } else {  // камни
        fellipse(x - 14, y + 4, 30, 9, C(0, 0, 0, 70));
        fcircle(x, y, 10, C(70, 66, 78));
        fcircle(x - 3, y - 3, 6, C(104, 100, 112));
        fcircle(x + 14, y + 5, 6, C(66, 62, 74));
        fcircle(x + 12, y + 3, 3, C(98, 94, 106));
        fcircle(x - 11, y + 7, 4, C(76, 72, 84));
    }
}
// ---------- меню «Как играть»: вкладки с рисунками ----------
static void drawWeaponIcon(int w, int cx, int cy, int s);
static void drawTorch(int x, int y);
static void iconAxe(int x, int y, int k);
static void iconStone(int x, int y, int r);
static const int HELP_TABS = 8;
static int helpTab = 0;
static float helpScroll = 0;
struct HelpLay {
    Rc tabs[HELP_TABS];
    Rc art, body, back, prev, next;
};
static HelpLay helpLay() {
    HelpLay L;
    int m = (int)(W * 0.03f), gap = 8, cols = 4;
    int th = fnorm.h + 16, top = (int)(H * 0.11f);
    int tw = (W - 2 * m - gap * (cols - 1)) / cols;
    for (int i = 0; i < HELP_TABS; i++) L.tabs[i] = {m + (i % cols) * (tw + gap), top + (i / cols) * (th + gap), tw, th};
    int y0 = top + 2 * (th + gap) + 4, backH = fnorm.h + 18, backY = H - backH - (int)(H * 0.025f);
    int ch = backY - 10 - y0, cw = W - 2 * m;
    if (W > H) {
        int aw = (int)(cw * 0.36f);
        L.art = {m, y0, aw, ch};
        L.body = {m + aw + 14, y0, cw - aw - 14, ch};
    } else {
        int ah = (int)(ch * 0.36f);
        L.art = {m, y0, cw, ah};
        L.body = {m, y0 + ah + 10, cw, ch - ah - 10};
    }
    int bw = max(220, (int)(W * 0.3f)), arw = max(90, (int)(W * 0.12f));
    L.back = {W / 2 - bw / 2, backY, bw, backH};
    L.prev = {L.back.x - arw - 14, backY, arw, backH};
    L.next = {L.back.x + bw + 14, backY, arw, backH};
    return L;
}
// подпись под рисунком (мелким шрифтом)
static void helpCap(const string& t, float x, float y) { textC(fsmall, t, C(215, 225, 240), x, y); }
static void drawHelpArt(int tab, const Rc& a) {
    frect(a.x, a.y, a.w, a.h, C(16, 26, 46));
    int u = min(a.w, a.h);
    switch (tab) {
        case 0: {  // управление: джойстик и кнопки
            int hr = (int)(u * 0.06f), hy = a.y + (int)(a.h * 0.12f);
            for (int i = 0; i < 4; i++) {
                int hx = a.x + (int)(a.w * (0.2f + 0.2f * i));
                fcircle(hx, hy, hr, C(60, 60, 60));
                ocircle(hx, hy, hr, 2, C(210, 210, 210));
                if (i == 0) {
                    frect(hx - hr / 3, hy - hr / 2, hr / 4, hr, C(230, 230, 235));
                    frect(hx + hr / 8, hy - hr / 2, hr / 4, hr, C(230, 230, 235));
                } else if (i == 1) {
                    frect(hx - hr / 2, hy - hr / 3, hr, hr * 4 / 5, C(200, 160, 90));
                    frect(hx - hr / 2, hy - hr / 3, hr, hr / 4, C(150, 110, 55));
                } else if (i == 2) {
                    frect(hx - hr / 3, hy - hr / 6, hr * 2 / 3, hr * 2 / 3, C(170, 175, 185));
                    fpoly({V((float)hx, (float)(hy - hr * 4 / 5)), V((float)(hx - hr / 4), (float)(hy - hr / 5)), V((float)(hx + hr / 4), (float)(hy - hr / 5))}, C(255, 170, 40));
                } else drawFlashlightIcon(hx - hr / 8, hy, hr * 3 / 5);
            }
            helpCap(T("hl_hud"), a.x + a.w / 2.0f, (float)(hy + hr + fsmall.h));
            int jr = (int)(u * 0.17f), jx = a.x + (int)(a.w * 0.27f), jy = a.y + (int)(a.h * 0.66f);
            fcircle(jx, jy, jr, C(55, 66, 88));
            ocircle(jx, jy, jr, 3, C(190, 200, 220));
            fcircle(jx + jr / 3, jy - jr / 4, jr * 2 / 5, C(215, 225, 245));
            helpCap(T("hl_joy"), (float)jx, (float)(jy + jr + fsmall.h));
            int br = (int)(u * 0.14f), bx = a.x + (int)(a.w * 0.74f), by = a.y + (int)(a.h * 0.7f);
            fcircle(bx, by, br, C(150, 45, 45));
            ocircle(bx, by, br, 3, C(255, 205, 205));
            drawWeaponIcon(W_AXE, bx, by, br * 9 / 10);
            helpCap(T("hl_atk"), (float)bx, (float)(by + br + fsmall.h));
            int r2 = br * 7 / 10, wx = bx, wy = by - br * 2 - 4;
            fcircle(wx, wy, r2, C(45, 80, 130));
            ocircle(wx, wy, r2, 3, C(200, 220, 255));
            fpoly({V((float)(wx - 14), (float)(wy - 4)), V((float)(wx - 3), (float)(wy - 11)), V((float)(wx - 3), (float)(wy + 3))}, C(235, 240, 255));
            fpoly({V((float)(wx + 14), (float)(wy + 4)), V((float)(wx + 3), (float)(wy + 11)), V((float)(wx + 3), (float)(wy - 3))}, C(235, 240, 255));
            helpCap(T("hl_sw"), (float)wx, (float)(wy - r2 - fsmall.h / 2 - 2));
            int mx = bx - br * 2 - 6, my = by - br / 3;
            fcircle(mx, my, r2, C(110, 70, 30));
            ocircle(mx, my, r2, 3, C(255, 220, 160));
            frect(mx - 6, my - 4, 12, 16, C(110, 35, 30));
            frect(mx - 3, my - 12, 6, 8, C(110, 35, 30));
            fcircle(mx, my - 16, 5, C(255, 150, 30));
            helpCap(T("hl_mo"), (float)mx, (float)(my + r2 + fsmall.h));
            break;
        }
        case 1: {  // выживание: шкалы, костёр, еда, адреналин
            int bx0 = a.x + a.w / 10, bw = a.w * 8 / 10, bh = max(14, u / 20), y = a.y + a.h / 12;
            frect(bx0, y, bw, bh + 4, C(80, 0, 0));
            frect(bx0, y, bw * 3 / 4, bh + 4, C(220, 30, 30));
            orect(bx0, y, bw, bh + 4, C(190, 210, 235), 2);
            y += bh + 14;
            frect(bx0, y, bw, bh, C(25, 35, 55));
            frect(bx0, y, bw * 55 / 100, bh, C(100, 170, 240));
            frect(bx0, y + bh * 55 / 100, bw * 40 / 100, bh * 45 / 100, C(60, 200, 80));
            orect(bx0, y, bw, bh, C(190, 210, 235), 2);
            y += bh + 14;
            int sw3 = (bw - 20) / 3;
            const Col sc[3] = {C(230, 150, 40), C(70, 150, 230), C(90, 210, 90)};
            const int fill[3] = {55, 40, 80};
            for (int i = 0; i < 3; i++) {
                int x0 = bx0 + i * (sw3 + 10);
                frect(x0, y, sw3, bh, C(30, 30, 36));
                frect(x0, y, sw3 * fill[i] / 100, bh, sc[i]);
                orect(x0, y, sw3, bh, C(190, 200, 215), 2);
            }
            int lx = bx0 + 2 * (sw3 + 10) + sw3 / 2, ly = y + bh + 6;
            fpoly({V((float)(lx + 4), (float)ly), V((float)(lx - 8), (float)(ly + 18)), V((float)lx, (float)(ly + 18)), V((float)(lx - 6), (float)(ly + 38)), V((float)(lx + 10), (float)(ly + 12)), V((float)(lx + 2), (float)(ly + 12))}, C(255, 90, 60));
            helpCap(T("hl_adr"), (float)lx, (float)(ly + 38 + fsmall.h));
            int fx = a.x + a.w * 26 / 100, fy = a.y + a.h * 78 / 100, f = (int)(g.t * 10) % 3;
            line((float)(fx - 28), (float)(fy + 12), (float)(fx + 28), (float)(fy - 2), 7, C(110, 70, 38));
            line((float)(fx - 28), (float)(fy - 2), (float)(fx + 28), (float)(fy + 12), 7, C(90, 58, 32));
            fcircle(fx, fy - 14, 20 + f, C(255, 110, 20));
            fcircle(fx, fy - 18, 12 + f / 2, C(255, 200, 70));
            fcircle(fx, fy - 20, 5, C(255, 245, 190));
            int ix = a.x + a.w * 68 / 100, iy = fy;
            frect(ix - 36, iy - 10, 40, 18, C(130, 80, 40));
            frect(ix - 36, iy - 10, 40, 6, C(215, 160, 70));
            frect(ix + 18, iy - 24, 20, 36, C(60, 160, 225));
            frect(ix + 18, iy - 24, 20, 6, C(210, 225, 235));
            break;
        }
        case 2: {  // враги и звери
            frect(a.x + 4, a.y + 4, a.w - 8, a.h - 8, C(30, 84, 40));
            auto at = [&](float fx, float fy) { return V(a.x + a.w * fx, a.y + a.h * fy); };
            Ent n;
            n.kind = K_NATIVE;
            n.hp = n.mx = 40;
            n.p = at(0.2f, 0.25f);
            drawEnemy(n, V(0, 0));
            helpCap(T("hl_native"), n.p.x, n.p.y + 46);
            Ent mu;
            mu.kind = K_MUTANT;
            mu.hp = mu.mx = 60;
            mu.p = at(0.5f, 0.25f);
            drawEnemy(mu, V(0, 0));
            helpCap(T("hl_mutant"), mu.p.x, mu.p.y + 46);
            Ent b1;
            b1.kind = K_BIRD;
            b1.hp = b1.mx = 6;
            b1.lake = 0;
            b1.p = at(0.8f, 0.17f);
            drawAnimal(b1, V(0, 0));
            Ent b2 = b1;
            b2.lake = 1;
            b2.fly = true;
            b2.p = at(0.8f, 0.3f);
            drawAnimal(b2, V(0, 0));
            helpCap(L(animalName(K_BIRD)), b1.p.x, b2.p.y + 36);
            Ent lz;
            lz.kind = K_LIZARD;
            lz.hp = lz.mx = 28;
            lz.dir = V(1, 0);
            lz.p = at(0.2f, 0.7f);
            drawAnimal(lz, V(0, 0));
            helpCap(L(animalName(K_LIZARD)), lz.p.x, lz.p.y + 40);
            fellipse((int)(a.x + a.w * 0.38f), (int)(a.y + a.h * 0.56f), (int)(a.w * 0.24f), (int)(a.h * 0.2f), C(40, 100, 170));
            const int fv[3] = {0, 3, 5};
            for (int i = 0; i < 3; i++) {
                Ent fi;
                fi.kind = K_FISH;
                fi.hp = fi.mx = 5;
                fi.var = fv[i];
                fi.p = at(0.43f + 0.06f * i, 0.62f + 0.03f * (i % 2));
                drawAnimal(fi, V(0, 0));
            }
            helpCap(L(animalName(K_FISH)), a.x + a.w * 0.5f, a.y + a.h * 0.8f);
            Ent rb;
            rb.kind = K_RABBIT;
            rb.hp = rb.mx = 6;
            rb.p = at(0.82f, 0.7f);
            drawAnimal(rb, V(0, 0));
            helpCap(L(animalName(K_RABBIT)), rb.p.x, rb.p.y + 34);
            break;
        }
        case 3: {  // оружие
            const int ws[8] = {W_AXE, W_SPEAR, W_MACHETE, W_BOW, W_XBOW, W_PISTOL, W_SLING, W_SPRAY};
            int cols = a.w >= a.h * 3 / 2 ? 4 : 2, rows = 8 / cols, gap = 8;
            int cw = (a.w - gap * (cols + 1)) / cols, chh = (a.h - gap * (rows + 1)) / rows;
            for (int i = 0; i < 8; i++) {
                int x = a.x + gap + (i % cols) * (cw + gap), y = a.y + gap + (i / cols) * (chh + gap);
                frect(x, y, cw, chh, C(24, 38, 66));
                orect(x, y, cw, chh, C(70, 95, 140), 2);
                drawWeaponIcon(ws[i], x + cw / 2, y + chh * 42 / 100, min(cw, chh) * 28 / 100);
                helpCap(L(WEAPONS[ws[i]].name), x + cw / 2.0f, y + chh * 86 / 100.0f);
            }
            break;
        }
        case 4: {  // снаряжение
            int cols = a.w >= a.h * 3 / 2 ? 3 : 2, rows = 6 / cols, gap = 8;
            int cw = (a.w - gap * (cols + 1)) / cols, chh = (a.h - gap * (rows + 1)) / rows;
            for (int i = 0; i < 6; i++) {
                int x = a.x + gap + (i % cols) * (cw + gap), y = a.y + gap + (i / cols) * (chh + gap);
                frect(x, y, cw, chh, C(24, 38, 66));
                orect(x, y, cw, chh, C(70, 95, 140), 2);
                int ix = x + cw / 2, iy = y + chh * 42 / 100, k = min(cw, chh) * 26 / 100;
                string cap;
                if (i == 0) {
                    cap = T("it_lighter");
                    frect(ix - k / 2, iy - k / 5, k, k * 3 / 4, C(170, 175, 185));
                    frect(ix - k / 2, iy - k / 2, k, k / 3, C(120, 125, 135));
                    int f = (int)(g.t * 10) % 3;
                    fpoly({V((float)ix, (float)(iy - k - f)), V((float)(ix - k / 3), (float)(iy - k / 2)), V((float)(ix + k / 3), (float)(iy - k / 2))}, C(255, 170, 40));
                    fcircle(ix, iy - k * 6 / 10, k / 5, C(255, 225, 110));
                } else if (i == 1) {
                    cap = T("it_flash");
                    fpoly({V((float)(ix + k), (float)iy), V((float)(ix + k * 3), (float)(iy - k * 3 / 2)), V((float)(ix + k * 3), (float)(iy + k * 3 / 2))}, C(255, 240, 170, 70));
                    drawFlashlightIcon(ix - k / 2, iy, k);
                } else if (i == 2) {
                    cap = T("hl_axe");
                    iconAxe(ix, iy, k);
                } else if (i == 3) {
                    cap = T("hl_scuba");
                    frect(ix - k / 3, iy - k / 2, k * 2 / 3, k, C(120, 140, 160));
                    fcircle(ix, iy - k * 6 / 10, k / 3, C(60, 160, 220));
                    line((float)(ix + k / 3), (float)(iy - k / 4), (float)(ix + k * 3 / 4), (float)(iy + k / 3), 3, C(60, 60, 70));
                } else if (i == 4) {
                    cap = T("it_armor");
                    fpoly({V((float)(ix - k), (float)(iy - k)), V((float)(ix + k), (float)(iy - k)), V((float)(ix + k), (float)iy), V((float)ix, (float)(iy + k * 6 / 5)), V((float)(ix - k), (float)iy)}, C(100, 170, 240));
                    fpoly({V((float)(ix - k * 3 / 4), (float)(iy - k * 3 / 4)), V((float)(ix + k * 3 / 4), (float)(iy - k * 3 / 4)), V((float)(ix + k * 3 / 4), (float)(iy - k / 10)), V((float)ix, (float)(iy + k * 3 / 4)), V((float)(ix - k * 3 / 4), (float)(iy - k / 10))}, C(150, 205, 255));
                } else {
                    cap = T("it_stealth");
                    fpoly({V((float)(ix - k), (float)(iy - k)), V((float)(ix + k), (float)(iy - k)), V((float)(ix + k), (float)iy), V((float)ix, (float)(iy + k * 6 / 5)), V((float)(ix - k), (float)iy)}, C(50, 140, 70));
                    fpoly({V((float)(ix - k * 3 / 4), (float)(iy - k * 3 / 4)), V((float)(ix + k * 3 / 4), (float)(iy - k * 3 / 4)), V((float)(ix + k * 3 / 4), (float)(iy - k / 10)), V((float)ix, (float)(iy + k * 3 / 4)), V((float)(ix - k * 3 / 4), (float)(iy - k / 10))}, C(95, 195, 115));
                }
                helpCap(cap, x + cw / 2.0f, y + chh * 86 / 100.0f);
            }
            break;
        }
        case 5: {  // пещеры: зал с факелом, сундуком, декором и лучом фонарика
            frect(a.x + 4, a.y + 4, a.w - 8, a.h - 8, C(20, 16, 26));
            frect(a.x + a.w / 12, a.y + a.h / 8, a.w * 5 / 6, a.h * 3 / 4, C(75, 62, 90));
            drawTorch(a.x + a.w / 8, a.y + a.h * 28 / 100);
            drawTorch(a.x + a.w * 7 / 8, a.y + a.h * 28 / 100);
            int pcx = a.x + a.w * 22 / 100, pcy = a.y + a.h * 68 / 100;
            fpoly({V((float)pcx, (float)pcy), V(pcx + a.w * 0.5f, pcy - a.h * 0.22f), V(pcx + a.w * 0.5f, pcy + a.h * 0.22f)}, C(255, 240, 170, 60));
            fcircle(pcx, pcy, 11, C(200, 160, 110));
            helpCap(T("hl_beam"), (float)pcx, (float)(pcy + 26));
            int chx = a.x + a.w * 62 / 100, chy = a.y + a.h * 62 / 100;
            frect(chx - 25, chy - 18, 50, 36, C(120, 80, 40));
            frect(chx - 25, chy - 18, 50, 12, C(160, 110, 55));
            frect(chx - 4, chy - 8, 8, 12, C(250, 205, 60));
            drawCaveDecoAt(0, a.x + a.w * 40 / 100, a.y + a.h * 50 / 100, 0);
            drawCaveDecoAt(1, a.x + a.w * 78 / 100, a.y + a.h * 44 / 100, 25);
            drawCaveDecoAt(2, a.x + a.w * 44 / 100, a.y + a.h * 78 / 100, 0);
            iconStone(a.x + a.w * 86 / 100, a.y + a.h * 72 / 100, 10);
            break;
        }
        case 6: {  // погода: ветер, дождь, гроза
            bool wide = a.w >= a.h * 3 / 2;
            int gap = 8, cw = wide ? (a.w - 4 * gap) / 3 : a.w - 2 * gap, chh = wide ? a.h - 2 * gap : (a.h - 4 * gap) / 3;
            for (int i = 0; i < 3; i++) {
                int x = a.x + gap + (wide ? i * (cw + gap) : 0), y = a.y + gap + (wide ? 0 : i * (chh + gap));
                Col bg = i == 0 ? C(120, 150, 175) : (i == 1 ? C(96, 102, 112) : C(34, 38, 58));
                frect(x, y, cw, chh, bg);
                orect(x, y, cw, chh, C(90, 120, 170), 2);
                for (int k = 0; k < 14; k++) {
                    unsigned h = (unsigned)(k + 3) * 2654435761u + (unsigned)i * 97u;
                    float f1 = (h & 1023) / 1023.0f, f2 = ((h >> 10) & 1023) / 1023.0f;
                    float px = x + 8 + f1 * (cw - 16), py = y + 8 + f2 * (chh * 0.75f - 8);
                    if (i == 0) {
                        float len = min(cw * 0.3f, 60.0f);
                        if (px + len < x + cw - 4) {
                            line(px, py, px + len * 0.5f, py + sinf(g.t * 2 + k) * 3, 2, C(255, 255, 255, 150));
                            line(px + len * 0.5f, py, px + len, py + 4, 2, C(255, 255, 255, 150));
                        }
                    } else if (py + 16 < y + chh - 4) {
                        line(px, py, px + 4, py + 14, 1, C(195, 212, 235));
                    }
                }
                if (i == 2) {
                    float bx = x + cw * 0.55f, by = y + 6;
                    V pts[6];
                    for (int k = 0; k < 6; k++) pts[k] = V(bx + ((k * 37) % 5 - 2) * 7.0f, by + k * (chh * 0.12f));
                    for (int k = 0; k < 5; k++) line(pts[k].x, pts[k].y, pts[k + 1].x, pts[k + 1].y, 4, C(250, 250, 255));
                    fcircle((int)(x + cw * 0.3f), (int)(y + chh * 0.78f), (int)(chh * 0.1f), C(150, 160, 175, 50));
                }
                helpCap(T(i == 0 ? "hl_wind" : (i == 1 ? "hl_rain" : "hl_storm")), x + cw / 2.0f, y + chh - fsmall.h);
            }
            break;
        }
        default: {  // советы: ночной лагерь
            frect(a.x + 4, a.y + 4, a.w - 8, a.h - 8, C(10, 16, 38));
            fcircle(a.x + a.w * 78 / 100, a.y + a.h * 22 / 100, u / 10, C(240, 236, 200));
            fcircle(a.x + a.w * 78 / 100 + u / 28, a.y + a.h * 22 / 100 - u / 40, u / 11, C(10, 16, 38));
            for (int i = 0; i < 12; i++) {
                unsigned h = (unsigned)(i + 5) * 2246822519u;
                fcircle(a.x + 10 + (int)((h & 1023) / 1023.0f * (a.w - 20)), a.y + 10 + (int)(((h >> 10) & 1023) / 1023.0f * (a.h * 0.4f)), 2, C(230, 235, 255));
            }
            frect(a.x + 4, a.y + a.h * 66 / 100, a.w - 8, a.h * 34 / 100 - 4, C(24, 70, 36));
            for (int i = 0; i < 2; i++) {
                int tx = a.x + a.w * (i == 0 ? 14 : 88) / 100, ty = a.y + a.h * 66 / 100;
                frect(tx - 5, ty - 8, 10, 26, C(80, 52, 30));
                fpoly({V((float)(tx - u / 9), (float)ty), V((float)tx, (float)(ty - u / 3)), V((float)(tx + u / 9), (float)ty)}, C(20, 90, 40));
            }
            int fx = a.x + a.w / 2, fy = a.y + a.h * 80 / 100, f = (int)(g.t * 10) % 3;
            blendMode(SDL_BLENDMODE_ADD);
            for (int i = 0; i < 8; i++) fcircle(fx, fy, (int)(u * 0.3f * (1 - i / 8.0f)), C(12, 8, 3));
            blendMode(SDL_BLENDMODE_BLEND);
            line((float)(fx - 28), (float)(fy + 12), (float)(fx + 28), (float)(fy - 2), 7, C(110, 70, 38));
            line((float)(fx - 28), (float)(fy - 2), (float)(fx + 28), (float)(fy + 12), 7, C(90, 58, 32));
            fcircle(fx, fy - 14, 20 + f, C(255, 110, 20));
            fcircle(fx, fy - 18, 12 + f / 2, C(255, 200, 70));
            fcircle(fx, fy - 20, 5, C(255, 245, 190));
            break;
        }
    }
    orect(a.x, a.y, a.w, a.h, C(90, 120, 170), 2);
}
// текст вкладки: абзацы через \n, при нехватке места прокручивается пальцем
static void drawHelpBody(const Rc& r) {
    string key = "hbody" + to_string(helpTab), full = T(key.c_str());
    int pad = 12, ww = r.w - 2 * pad - 14, view = r.h - 2 * pad;
    auto build = [&](Font& f) {
        vector<string> out;
        size_t pos = 0;
        while (true) {
            size_t nl = full.find('\n', pos);
            string par = full.substr(pos, nl == string::npos ? string::npos : nl - pos);
            for (auto& ln : wrapText(f, par, ww)) out.push_back(ln);
            out.push_back("");
            if (nl == string::npos) break;
            pos = nl + 1;
        }
        return out;
    };
    auto totalH = [&](Font& f, const vector<string>& l) {
        int h = 0;
        for (auto& ln : l) h += ln.empty() ? f.h / 2 : f.h + 4;
        return h;
    };
    Font* hf = &fnorm;
    vector<string> ls = build(fnorm);
    if (totalH(fnorm, ls) > view) {
        hf = &fsmall;
        ls = build(fsmall);
    }
    int total = totalH(*hf, ls);
    helpScroll = clampf(helpScroll, 0.0f, (float)max(0, total - view));
    frect(r.x, r.y, r.w, r.h, C(14, 22, 40));
    orect(r.x, r.y, r.w, r.h, C(70, 95, 140), 2);
    int y = r.y + pad - (int)helpScroll;
    for (auto& ln : ls) {
        int lh = ln.empty() ? hf->h / 2 : hf->h + 4;
        if (!ln.empty() && y >= r.y + 2 && y + hf->h <= r.y + r.h - 2) text(*hf, ln, r.x + pad, y, C(225, 232, 225));
        y += lh;
    }
    if (total > view) {  // полоса прокрутки
        int th = max(30, view * view / total), ty = r.y + pad + (int)((view - th) * helpScroll / (float)(total - view));
        frect(r.x + r.w - 10, r.y + pad, 4, view, C(40, 55, 85));
        frect(r.x + r.w - 10, ty, 4, th, C(140, 175, 230));
    }
}
static void helpBtn(const Rc& b, bool on, const string& label) {
    frect(b.x, b.y, b.w, b.h, on ? C(60, 110, 70) : C(30, 45, 75));
    orect(b.x, b.y, b.w, b.h, on ? C(150, 255, 170) : C(100, 135, 190), 2);
    textC(fnorm, label, C(235, 240, 235), b.x + b.w / 2.0f, b.y + b.h / 2.0f);
}
static void drawHelp() {
    frect(0, 0, W + 500, H + 500, C(8, 14, 30));
    textC(fbig, T("howto"), C(235, 235, 210), W / 2.0f, H * 0.05f);
    HelpLay L = helpLay();
    for (int i = 0; i < HELP_TABS; i++) {
        string k = "htab" + to_string(i), name = T(k.c_str());
        const Rc& b = L.tabs[i];
        bool on = i == helpTab;
        frect(b.x, b.y, b.w, b.h, on ? C(60, 110, 70) : C(30, 45, 75));
        orect(b.x, b.y, b.w, b.h, on ? C(150, 255, 170) : C(100, 135, 190), 2);
        Font& f = textW(fnorm, name) > b.w - 12 ? fsmall : fnorm;
        textC(f, name, C(235, 240, 235), b.x + b.w / 2.0f, b.y + b.h / 2.0f);
    }
    drawHelpArt(helpTab, L.art);
    drawHelpBody(L.body);
    helpBtn(L.back, false, T("h_back"));
    helpBtn(L.prev, false, "<");
    helpBtn(L.next, false, ">");
}

// ---------- рисование острова ----------
static inline int sx(V v, V cam) { return (int)(v.x - cam.x); }
static inline int sy(V v, V cam) { return (int)(v.y - cam.y); }

static void drawMountain(int cx, int cy, float k) { drawMountainD(cx, cy, k); }

static void drawChestAt(int cx, int cy, const Chest& c) { drawChestD(cx, cy, c.kind); }
static void drawYacht(V cam) {
    int x = sx(YACHT_C, cam), y = sy(YACHT_C, cam);
    if (x < -320 || x > W + 320 || y < -220 || y > H + 220) return;
    drawYachtD(x, y);
}
static void drawShoreContainers(V cam) {  // грузовые контейнеры стоят на берегу, посередине проход с сундуками
    int x0 = sx(SHORE_CONT, cam), y0 = sy(SHORE_CONT, cam);
    if (x0 < -200 || x0 > W + 200 || y0 < -300 || y0 > H + 100) return;
    drawContainersD(x0, y0);
}
static void drawDeadShark(int x, int y, int ang) {
    fellipse(x - 40, y - 12, 80, 28, C(120, 18, 22, 110));  // лужа крови
    drawSharkShape(x, y, (float)ang, 6.0f, true);
}

// ---------- выбор сложности (после «Играть») ----------
static vector<MItem> diffItems() {
    int fullW = (int)(W * 0.82f), bh = (int)(H * 0.1f), icg = max(8, bh / 6), bw = fullW - bh - icg;  // справа от кнопки — квадрат с иконкой
    int x = (W - fullW) / 2, y0 = (int)(H * 0.24f), gap = (int)(bh * 1.15f);
    vector<MItem> r;
    const char* keys[6] = {"df0", "df1", "df2", "df3", "df4", "back"};
    for (int i = 0; i < 6; i++) r.push_back({keys[i], {x, y0 + i * gap + (i == 5 ? gap / 3 : 0), i == 5 ? fullW : bw, i == 5 ? (int)(bh * 0.7f) : bh}});
    return r;
}
static void drawAchIcon(int id, int cx, int cy, int s, bool on, Col bg);
// рамка как у иконок миров Terraria: тёмный контур, светлый скос, внутри сцена с градиентом
static Rc iconFrame(const Rc& r, Col top, Col bot) {
    int b = max(3, r.w / 22);
    frect(r.x, r.y, r.w, r.h, C(26, 22, 18));
    frect(r.x + 1, r.y + 1, r.w - 2, b, C(196, 176, 124));                  // светлый скос сверху и слева
    frect(r.x + 1, r.y + 1, b, r.h - 2, C(196, 176, 124));
    frect(r.x + 1, r.y + r.h - 1 - b, r.w - 2, b, C(88, 66, 38));           // тёмный скос снизу и справа
    frect(r.x + r.w - 1 - b, r.y + 1, b, r.h - 2, C(88, 66, 38));
    int ib = b + 3;
    frect(r.x + ib - 2, r.y + ib - 2, r.w - 2 * ib + 4, r.h - 2 * ib + 4, C(30, 24, 18));
    Rc in = {r.x + ib, r.y + ib, r.w - 2 * ib, r.h - 2 * ib};
    int n = 12;
    for (int i = 0; i < n; i++) {
        float t = i / (float)(n - 1);
        frect(in.x, in.y + in.h * i / n, in.w, in.h / n + 2, C((int)(top.r + (bot.r - top.r) * t), (int)(top.g + (bot.g - top.g) * t), (int)(top.b + (bot.b - top.b) * t)));
    }
    return in;
}
static void iconRaccoon(const Rc& in) {  // енот
    int cx = in.x + in.w / 2, cy = in.y + in.h / 2;
    float k = in.w / 100.0f;
    auto E = [&](float u, float v, float rx, float ry, Col c) { fellipse((int)(cx + (u - rx) * k), (int)(cy + (v - ry) * k), max(1, (int)(2 * rx * k)), max(1, (int)(2 * ry * k)), c); };
    auto Ci = [&](float u, float v, float r, Col c) { fcircle((int)(cx + u * k), (int)(cy + v * k), max(1, (int)(r * k)), c); };
    auto Ln = [&](float u1, float v1, float u2, float v2, float w, Col c) { line(cx + u1 * k, cy + v1 * k, cx + u2 * k, cy + v2 * k, max(1, (int)(w * k)), c); };
    auto Pg = [&](vector<pair<float, float>> pts, Col c) {
        vector<V> v;
        for (auto& p : pts) v.push_back(V(cx + p.first * k, cy + p.second * k));
        fpoly(v, c);
    };
    frect(in.x, in.y + in.h * 82 / 100, in.w, in.h * 18 / 100, C(36, 80, 40));                     // трава
    for (int i = 0; i < 6; i++) Ln(-44 + i * 17.0f, 42, -46 + i * 17.0f, 36, 1.2f, C(70, 130, 60));
    for (int i = 0; i < 6; i++) {  // полосатый хвост
        float t = i / 5.0f;
        E(28 + 16 * t, 24 - 36 * t * (1.0f + 0.2f * t), 11 - 3 * t, 8 - 2 * t, i % 2 ? C(46, 46, 54) : C(152, 152, 160));
    }
    E(0, 32, 25, 17, C(120, 120, 128));                                                              // тело
    E(0, 36, 14, 12, C(164, 164, 172));
    E(-12, 46, 7, 4, C(54, 54, 62));                                                                  // лапы
    E(12, 46, 7, 4, C(54, 54, 62));
    Pg({{-26, -18}, {-20, -40}, {-9, -26}}, C(132, 132, 140));                                       // уши
    Pg({{26, -18}, {20, -40}, {9, -26}}, C(132, 132, 140));
    Pg({{-23, -22}, {-20, -35}, {-13, -26}}, C(72, 52, 58));
    Pg({{23, -22}, {20, -35}, {13, -26}}, C(72, 52, 58));
    E(0, -6, 31, 24, C(150, 150, 158));                                                               // голова
    E(-21, 6, 13, 10, C(238, 238, 244));                                                              // белые щёки
    E(21, 6, 13, 10, C(238, 238, 244));
    Pg({{-3, -30}, {3, -30}, {5, -12}, {-5, -12}}, C(64, 64, 72));                                   // полоса на лбу
    E(-13, -8, 12, 7, C(32, 32, 40));                                                                 // «маска» вокруг глаз
    E(13, -8, 12, 7, C(32, 32, 40));
    Ln(-8, -9, 8, -9, 6, C(32, 32, 40));
    Ci(-13, -8, 4.2f, C(250, 250, 250));                                                              // глаза
    Ci(13, -8, 4.2f, C(250, 250, 250));
    Ci(-12, -8, 2.4f, C(14, 12, 12));
    Ci(14, -8, 2.4f, C(14, 12, 12));
    Ci(-11, -9.5f, 1, C(255, 255, 255));
    Ci(15, -9.5f, 1, C(255, 255, 255));
    E(0, 7, 13, 10, C(244, 244, 248));                                                                // морда
    E(0, 2, 5.5f, 3.6f, C(18, 18, 22));                                                               // нос
    Ci(-1.5f, 1, 1, C(120, 120, 130));
    Ln(0, 5, 0, 10, 1, C(60, 60, 66));
    Ln(0, 10, -4, 12, 1, C(60, 60, 66));
    Ln(0, 10, 4, 12, 1, C(60, 60, 66));
    for (int sgn = -1; sgn <= 1; sgn += 2)  // усы
        for (int j = 0; j < 3; j++) Ln(sgn * 14.0f, 6.0f + j * 2, sgn * 34.0f, 2.0f + j * 6, 0.8f, C(240, 240, 244));
    for (int j = 0; j < 7; j++) Ln(-24 + j * 8.0f, -18 + (j % 3) * 3, -22 + j * 8.0f, -14 + (j % 3) * 3, 0.9f, C(112, 112, 122));  // шерсть
}
static void iconMonitor(const Rc& in) {  // варан
    int cx = in.x + in.w / 2, cy = in.y + in.h / 2;
    float k = in.w / 100.0f;
    auto E = [&](float u, float v, float rx, float ry, Col c) { fellipse((int)(cx + (u - rx) * k), (int)(cy + (v - ry) * k), max(1, (int)(2 * rx * k)), max(1, (int)(2 * ry * k)), c); };
    auto Ci = [&](float u, float v, float r, Col c) { fcircle((int)(cx + u * k), (int)(cy + v * k), max(1, (int)(r * k)), c); };
    auto Ln = [&](float u1, float v1, float u2, float v2, float w, Col c) { line(cx + u1 * k, cy + v1 * k, cx + u2 * k, cy + v2 * k, max(1, (int)(w * k)), c); };
    auto Pg = [&](vector<pair<float, float>> pts, Col c) {
        vector<V> v;
        for (auto& p : pts) v.push_back(V(cx + p.first * k, cy + p.second * k));
        fpoly(v, c);
    };
    Ci(30, -34, 9, C(255, 230, 140));                                                                 // солнце
    Ci(30, -34, 6, C(255, 246, 200));
    frect(in.x, in.y + in.h * 70 / 100, in.w, in.h * 30 / 100, C(190, 146, 86));                    // песок
    frect(in.x, in.y + in.h * 88 / 100, in.w, in.h * 12 / 100, C(60, 130, 190));                    // вода реки
    for (int i = 0; i < 4; i++) Ln(-40 + i * 24.0f, 43, -30 + i * 24.0f, 43, 1, C(170, 215, 245));
    E(-40, 30, 9, 6, C(120, 100, 82));                                                                // камни
    E(-34, 33, 6, 4, C(144, 124, 102));
    Col body = C(94, 122, 64), dark = C(62, 86, 44), belly = C(190, 190, 120), spot = C(230, 214, 110);
    Ln(-14, 14, -26, 20, 9, body);                                                                    // хвост (сужается)
    Ln(-26, 20, -38, 16, 7, body);
    Ln(-38, 16, -46, 6, 5, dark);
    Ln(-46, 6, -48, -2, 3, dark);
    for (int sgn = 0; sgn < 2; sgn++) {  // лапы с когтями
        float bx = sgn ? 14.0f : -12.0f;
        Ln(bx, 15, bx + (sgn ? 7.0f : -5.0f), 25, 5, dark);
        Ln(bx + (sgn ? 7.0f : -5.0f), 25, bx + (sgn ? 13.0f : -9.0f), 28, 4, dark);
        for (int c2 = 0; c2 < 3; c2++) Ln(bx + (sgn ? 13.0f : -9.0f), 28, bx + (sgn ? 17.0f : -13.0f) + c2 * 1.5f, 31 - c2, 1, C(230, 226, 210));
        float bx2 = sgn ? 20.0f : -4.0f;
        Ln(bx2, 12, bx2 + 4, 21, 4, body);
        Ln(bx2 + 4, 21, bx2 + 9, 24, 3, body);
    }
    E(2, 8, 25, 11, body);                                                                            // тело
    E(2, 5, 22, 7, dark);                                                                             // тёмная спина
    E(4, 14, 20, 4.5f, belly);                                                                        // брюхо
    for (int i = 0; i < 6; i++) {  // поперечные полосы и пятна
        Ln(-14 + i * 6.0f, 1, -13 + i * 6.0f, 9, 2, dark);
        Ci(-12 + i * 6.0f, 4, 1.2f, spot);
    }
    Pg({{20, 2}, {30, -4}, {34, 4}, {22, 14}}, body);                                                // шея
    E(37, -1, 11, 7, body);                                                                           // голова
    E(46, 2, 7, 4.2f, C(104, 132, 72));                                                               // морда
    Ci(40, -4, 2.8f, C(246, 214, 70));                                                                // глаз
    Ci(40.6f, -4, 1.4f, C(14, 12, 10));
    Ci(49, 0, 0.8f, C(30, 40, 24));
    Ln(38, 4, 52, 4, 1, C(40, 56, 30));                                                               // рот
    Ln(52, 4, 56, 4, 1.2f, C(220, 60, 80));                                                           // язык
    Ln(56, 4, 59, 2, 1, C(220, 60, 80));
    Ln(56, 4, 59, 6, 1, C(220, 60, 80));
}
static void iconBoss(const Rc& in) {  // главный босс игры: рогатый монстр с трещинами лавы
    int cx = in.x + in.w / 2, cy = in.y + in.h / 2 + in.h / 18;
    float k = in.w / 100.0f;
    auto E = [&](float u, float v, float rx, float ry, Col c) { fellipse((int)(cx + (u - rx) * k), (int)(cy + (v - ry) * k), max(1, (int)(2 * rx * k)), max(1, (int)(2 * ry * k)), c); };
    auto Ci = [&](float u, float v, float r, Col c) { fcircle((int)(cx + u * k), (int)(cy + v * k), max(1, (int)(r * k)), c); };
    auto Ln = [&](float u1, float v1, float u2, float v2, float w, Col c) { line(cx + u1 * k, cy + v1 * k, cx + u2 * k, cy + v2 * k, max(1, (int)(w * k)), c); };
    auto Pg = [&](vector<pair<float, float>> pts, Col c) {
        vector<V> v;
        for (auto& p : pts) v.push_back(V(cx + p.first * k, cy + p.second * k));
        fpoly(v, c);
    };
    for (int i = 0; i < 14; i++) {  // звёзды пустоты
        unsigned h = (unsigned)(i + 3) * 2654435761u;
        Ci(-46 + (int)((h & 1023) / 1023.0f * 92), -46 + (int)(((h >> 10) & 1023) / 1023.0f * 40), 0.7f + (i % 3) * 0.3f, C(220, 200, 255));
    }
    for (int r = 3; r >= 1; r--) Ci(0, 0, 14.0f + r * 9, C(120, 30, 120, 40));                      // сияние
    Ln(-30, 6, -44, 30, 6, C(84, 22, 36));                                                            // руки с когтями
    Ln(30, 6, 44, 30, 6, C(84, 22, 36));
    Ci(-44, 32, 6, C(60, 14, 26));
    Ci(44, 32, 6, C(60, 14, 26));
    for (int c2 = -1; c2 <= 1; c2++) {
        Ln(-44 + c2 * 4.0f, 36, -45 + c2 * 5.0f, 44, 1.5f, C(235, 225, 205));
        Ln(44 + c2 * 4.0f, 36, 45 + c2 * 5.0f, 44, 1.5f, C(235, 225, 205));
    }
    Pg({{-22, -14}, {-40, -42}, {-30, -46}, {-14, -22}}, C(232, 222, 200));                         // рога
    Pg({{22, -14}, {40, -42}, {30, -46}, {14, -22}}, C(232, 222, 200));
    Pg({{-14, -22}, {-24, -48}, {-18, -49}, {-8, -24}}, C(214, 204, 182));
    Pg({{14, -22}, {24, -48}, {18, -49}, {8, -24}}, C(214, 204, 182));
    Ci(0, 4, 29, C(112, 26, 44));                                                                     // голова
    Ci(0, 4, 29, C(112, 26, 44));
    E(0, 14, 20, 12, C(90, 20, 36));
    Ln(-8, -10, -2, 2, 1.2f, C(255, 140, 40));                                                        // трещины лавы
    Ln(-2, 2, -9, 12, 1.2f, C(255, 140, 40));
    Ln(10, -12, 4, -2, 1.2f, C(255, 140, 40));
    Ln(4, -2, 12, 6, 1.2f, C(255, 140, 40));
    for (int sgn = -1; sgn <= 1; sgn += 2) {  // жёлтые глаза со свечением
        Ci(sgn * 12.0f, -1, 7.5f, C(255, 220, 60, 90));
        E(sgn * 12.0f, -1, 5.2f, 3.4f, C(255, 232, 40));
        E(sgn * 12.0f, -1, 1.2f, 3.2f, C(20, 6, 6));
    }
    Pg({{-14, 15}, {14, 15}, {10, 24}, {0, 20}, {-10, 24}}, C(30, 4, 8));                           // пасть
    for (int i = 0; i < 4; i++) {
        Pg({{-9.0f + i * 5.5f, 15}, {-7.0f + i * 5.5f, 15}, {-8.0f + i * 5.5f, 21}}, C(250, 248, 240));
    }
    ocircle((int)(cx), (int)(cy + 4 * k), (int)(40 * k), max(1, (int)(1.5f * k)), C(230, 60, 80, 150));  // кольцо удара
}
static void drawDiffIcon(int kind, const Rc& r, bool locked) {
    static const Col tops[5] = {C(24, 58, 40), C(236, 178, 96), C(60, 10, 18), C(138, 196, 250), C(24, 8, 52)};
    static const Col bots[5] = {C(52, 100, 58), C(150, 100, 56), C(18, 2, 8), C(226, 242, 255), C(70, 24, 110)};
    Rc in = iconFrame(r, tops[kind], bots[kind]);
    int cx = in.x + in.w / 2, cy = in.y + in.h / 2;
    if (kind == 0) iconRaccoon(in);
    else if (kind == 1) iconMonitor(in);
    else if (kind == 2) {
        for (int i = 0; i < 10; i++) {  // угли над землёй
            unsigned h = (unsigned)(i + 9) * 2246822519u;
            fcircle(in.x + 6 + (int)((h & 1023) / 1023.0f * (in.w - 12)), in.y + 6 + (int)(((h >> 10) & 1023) / 1023.0f * (in.h - 12)), 1, C(255, 120, 40));
        }
        drawAchIcon(15, cx, cy, in.w * 42 / 100, true, C(0, 0, 0));
    } else if (kind == 3) {
        fellipse(in.x + in.w * 10 / 100, in.y + in.h * 14 / 100, in.w * 30 / 100, in.h * 12 / 100, C(255, 255, 255));  // облака
        fellipse(in.x + in.w * 52 / 100, in.y + in.h * 22 / 100, in.w * 34 / 100, in.h * 12 / 100, C(255, 255, 255));
        frect(in.x, in.y + in.h * 86 / 100, in.w, in.h * 14 / 100, C(110, 200, 110));
        for (int i = 0; i < 5; i++) fcircle(in.x + in.w * (12 + i * 19) / 100, in.y + in.h * 90 / 100, max(2, in.w / 30), i % 2 ? C(255, 150, 190) : C(255, 230, 120));
        drawAchIcon(14, cx, cy, in.w * 40 / 100, true, C(0, 0, 0));
    } else iconBoss(in);
    if (locked) {  // секретная сложность ещё закрыта
        frect(r.x, r.y, r.w, r.h, C(0, 0, 0, 150));
        int is = r.h / 3;
        frect(cx - is * 6 / 10, cy - is / 10, is * 12 / 10, is * 9 / 10, C(205, 205, 215));
        ocircle(cx, cy - is / 10, is * 45 / 100, 4, C(205, 205, 215));
        frect(cx - 3, cy + is * 2 / 10, 6, is * 4 / 10, C(60, 40, 90));
    }
}
static Uint32 diffMsgUntil = 0;  // до какого момента показывать «Пройдите игру…»
static void drawDiff() {  // справа от каждой кнопки — иконка животного в рамке
    frect(0, 0, W + 500, H + 500, C(8, 14, 30));
    textC(fhuge, T("diff_title"), C(235, 235, 210), W / 2.0f, H * 0.14f);
    const Col cols[6] = {C(35, 70, 55), C(100, 65, 30), C(115, 30, 35), C(40, 70, 115), C(85, 40, 130), C(50, 50, 60)};
    auto items = diffItems();
    for (size_t i = 0; i < items.size(); i++) {
        const Rc& r = items[i].r;
        frect(r.x, r.y, r.w, r.h, cols[i]);
        orect(r.x, r.y, r.w, r.h, C(200, 220, 200), 4);
        if (i < 5) {
            textC(fbig, T(items[i].key.c_str()), C(240, 245, 240), r.x + r.w / 2.0f, r.y + r.h * 0.34f);
            string dk = string("dfd") + to_string(i);
            textC(fnorm, T(dk.c_str()), C(210, 225, 215), r.x + r.w / 2.0f, r.y + r.h * 0.74f);
        } else {
            textC(fbig, T("back"), C(240, 245, 240), r.x + r.w / 2.0f, r.y + r.h / 2.0f);
        }
    }
    const Rc& r4 = items[4].r;  // секретная: фиолетовая рамка, замок до первого прохождения
    orect(r4.x, r4.y, r4.w, r4.h, C(200, 140, 255), 4);
    if (!beaten) frect(r4.x, r4.y, r4.w, r4.h, C(0, 0, 0, 90));
    int icg = max(8, r4.h / 6);
    for (int i = 0; i < 5; i++) drawDiffIcon(i, Rc{items[i].r.x + items[i].r.w + icg, items[i].r.y, items[i].r.h, items[i].r.h}, i == 4 && !beaten);
    if (SDL_GetTicks() < diffMsgUntil) {
        frect(r4.x, r4.y, r4.w, r4.h, C(70, 20, 30));
        orect(r4.x, r4.y, r4.w, r4.h, C(255, 120, 120), 4);
        textC(fnorm, T("df_locked"), C(255, 230, 230), r4.x + r4.w / 2.0f, r4.y + r4.h / 2.0f);
    }
}
// реки: песчаные берега и плавный переход воды в океан
// =====================================================================
//  ДЕТАЛИЗАЦИЯ ПРИРОДЫ: деревья, кусты, пни, костёр, озёра, реки, камыши, входы в пещеры.
//  Функции только рисуют (своей логики нет). Свет падает слева-сверху, поэтому тени уходят вправо-вниз.
//  Количество деталей зависит от настройки графики gfx: 0 — просто, 1 — средне, 2 — максимум.
//  Свой хэш вместо rnd(): вид объектов стабилен от кадра к кадру и не трогает генератор мира.
// =====================================================================
// круг с шагом по вертикали: step 2 — вдвое меньше прямоугольников, вид почти тот же (так же рисует fcircle у больших кругов)
static void natBlob(int cx, int cy, int r, Col c, int step) {
    if (r <= 0) return;
    if (r <= 3 || step <= 1) {
        fcircle(cx, cy, r, c);
        return;
    }
    if (cx + r < 0 || cx - r > W || cy + r < 0 || cy - r > H) return;
    for (int dy = -r; dy <= r; dy += step) {
        float dyc = dy + (step - 1) * 0.5f;
        int dx = (int)sqrtf(max(0.0f, r * r - dyc * dyc));
        addSpan(cx - dx, cx + dx, cy + dy, min(step, r - dy + 1));
    }
    flushSpans(c);
}
// ---------- деревья ----------
static void drawTreeShadow(int x, int y, bool snow) {  // падающая тень на землю
    Col sh = snow ? C(40, 62, 96, 46) : C(0, 14, 0, 60);
    fellipse(x - 16, y + 13, 64, 22, sh);
    if (gfx == 2) {
        fellipse(x - 2, y + 17, 40, 13, snow ? C(40, 62, 96, 40) : C(0, 10, 0, 50));
        line((float)x, (float)(y + 26), (float)(x + 26), (float)(y + 31), 5, sh);  // тень от ствола
    }
}
static void drawTreeTrunk(int x, int y, bool snow, int seed) {
    Col bark = C(88, 54, 26), barkD = C(58, 35, 16), barkL = C(128, 86, 46);
    // --- ствол: сужается кверху, расширяется у корней, с корой ---
    if (gfx == 0) {
        frect(x - 5, y - 2, 10, 30, bark);
        frect(x - 5, y - 2, 3, 30, barkL);
        return;
    }
    line((float)(x - 8), (float)(y + 26), (float)(x - 16), (float)(y + 31), 2, barkD);  // корни
    line((float)(x + 8), (float)(y + 26), (float)(x + 16), (float)(y + 31), 2, barkD);
    fpoly({V(x - 5, y - 2), V(x + 5, y - 2), V(x + 7, y + 22), V(x + 11, y + 28), V(x - 11, y + 28), V(x - 7, y + 22)}, bark);
    if (gfx == 2) {
        fpoly({V(x + 1, y - 2), V(x + 5, y - 2), V(x + 7, y + 22), V(x + 11, y + 28), V(x + 3, y + 28)}, barkD);       // тень справа
        fpoly({V(x - 5, y - 2), V(x - 2, y - 2), V(x - 3, y + 22), V(x - 6, y + 28), V(x - 11, y + 28), V(x - 7, y + 22)}, barkL);  // свет слева
    } else {
        line((float)(x - 4), (float)(y + 12), (float)(x - 6), (float)(y + 28), 1, barkL);  // свет слева и тень справа тонкими линиями
        line((float)(x - 3), (float)(y + 12), (float)(x - 5), (float)(y + 28), 1, barkL);
        line((float)(x + 5), (float)(y + 12), (float)(x + 8), (float)(y + 28), 1, barkD);
        line((float)(x + 4), (float)(y + 12), (float)(x + 7), (float)(y + 28), 1, barkD);
    }
    int ng = gfx == 2 ? 5 : 3;
    for (int k = 0; k < ng; k++) {  // продольные бороздки коры
        float bx = gfx == 2 ? x - 6 + k * 3.0f : x - 4 + k * 4.0f;
        bx += natF(seed, 10 + k) - 0.5f;
        float y0 = y + 12 + natF(seed, 30 + k) * 4, len = 7 + natF(seed, 20 + k) * 6;
        float dxk = ((float)k - (ng - 1) / 2.0f) * 0.5f;
        line(bx, y0, bx + dxk, y0 + len, 1, barkD);
        if (gfx == 2) line(bx + 1, y0 + 2, bx + 1 + dxk, y0 + len - 3, 1, natShade(barkL, -8, 150));
    }
    line((float)(x - 7), (float)(y + 18), (float)(x - 2), (float)(y + 19), 1, barkD);  // поперечные трещинки
    line((float)(x + 1), (float)(y + 23), (float)(x + 7), (float)(y + 22), 1, barkD);
    if (gfx == 2) {
        fellipse(x + 2, y + 16, 4, 5, barkD);  // сучок
        fellipse(x + 3, y + 17, 2, 3, bark);
        if (!snow) {  // мох на сыром боку ствола
            fellipse(x - 11, y + 21, 5, 7, C(52, 100, 40, 210));
            fellipse(x - 10, y + 22, 3, 4, C(86, 140, 62, 210));
        }
    }
    if (snow) fellipse(x - 10, y + 26, 20, 4, C(236, 244, 250, 220));  // снег у корней
}
static void drawTreeCrown(int x, int y, bool snow, int seed) {
    int tint = (int)(natF(seed, 1) * 18) - 9;  // каждое дерево чуть другого оттенка
    Col dk = snow ? C(98, 142, 132) : C(10, 54, 20), md = snow ? C(138, 182, 168) : C(20, 84, 32);
    Col lt = snow ? C(180, 214, 206) : C(36, 118, 46), hl = snow ? C(228, 244, 246) : C(78, 166, 80);
    dk = natShade(dk, tint / 2);
    md = natShade(md, tint);
    lt = natShade(lt, tint);
    hl = natShade(hl, tint);
    auto blob = [&](int bx, int by, int r, Col c) { natBlob(bx, by, r, c, gfx == 2 ? (r >= 14 ? 2 : 1) : (r >= 6 ? 2 : 1)); };
    if (gfx == 0) {
        y -= 10;
        fcircle(x, y, 22, snow ? C(170, 205, 190) : C(15, 70, 25));
        fcircle(x - 6, y - 6, 11, md);
        return;
    }
    y -= 10;  // крона приподнята над стволом, поэтому кора хорошо видна
    // --- крона: тёмный объём, средние доли, освещённые доли и блики ---
    if (gfx == 2)
        for (int k = 0; k < 8; k++) {  // неровный силуэт
            float a = k * (6.2832f / 8) + natF(seed, 50 + k) * 0.5f;
            fcircle(x + (int)(cosf(a) * 20), y + 3 + (int)(sinf(a) * 19), 4, dk);
        }
    blob(x + 2, y + 4, 22, dk);
    blob(x - 13, y + 3, 11, dk);
    blob(x + 14, y + 2, 11, dk);
    if (gfx == 2) blob(x, y - 10, 13, dk);
    static const int mdL[5][3] = {{-1, 0, 19}, {1, -12, 11}, {-12, -1, 10}, {12, -2, 10}, {-7, 9, 9}};
    int nm = gfx == 2 ? 5 : 3;
    for (int k = 0; k < nm; k++) blob(x + mdL[k][0], y + mdL[k][1], mdL[k][2] + (int)(natF(seed, 60 + k) * 2), md);
    blob(x + 9, y + 9, 8, natMix(md, dk, 0.5f));  // тёмный карман справа-снизу
    static const int ltL[4][3] = {{-7, -7, 11}, {3, -13, 8}, {-14, 1, 6}, {6, -4, 7}};
    int nlt = gfx == 2 ? 4 : 3;
    for (int k = 0; k < nlt; k++) blob(x + ltL[k][0], y + ltL[k][1], ltL[k][2], lt);
    static const int hlL[4][3] = {{-10, -11, 5}, {-3, -15, 4}, {-15, -4, 3}, {2, -8, 3}};
    int nh = gfx == 2 ? 4 : 2;
    for (int k = 0; k < nh; k++) fcircle(x + hlL[k][0], y + hlL[k][1], hlL[k][2], hl);
    if (gfx == 2) {  // отдельные листья
        for (int k = 0; k < 12; k++) {
            float a = natF(seed, 80 + k) * 6.2832f, rr = 4 + natF(seed, 100 + k) * 15;
            int px = x + (int)(cosf(a) * rr), py = y + (int)(sinf(a) * rr);
            bool lit = (px < x + 2 && py < y + 2);
            frect(px, py, 2, 2, lit ? hl : natMix(md, dk, 0.5f));
        }
    }
    if (snow) {  // шапки снега на ветвях
        fellipse(x - 14, y - 17, 17, 7, C(240, 248, 252));
        fellipse(x - 2, y - 20, 13, 5, C(240, 248, 252));
        if (gfx == 2) {
            fellipse(x + 6, y - 10, 11, 5, C(226, 238, 246));
            fellipse(x - 17, y - 3, 8, 4, C(236, 245, 250));
        }
    }
}

static void drawTree(int x, int y, bool snow, int seed) {
    drawTreeTrunk(x, y, snow, seed);
    drawTreeCrown(x, y, snow, seed);
}

// ---------- кусты и пеньки ----------
static void drawBush(int x, int y, bool ok, bool snow, int seed) {
    int tint = (int)(natF(seed, 3) * 14) - 7;
    Col dk = natShade(C(14, 66, 26), tint / 2), md = natShade(C(24, 94, 38), tint);
    Col lt = natShade(C(42, 126, 56), tint), hl = natShade(C(88, 168, 84), tint);
    auto blob = [&](int bx, int by, int r, Col c) { natBlob(bx, by, r, c, gfx == 2 ? (r >= 14 ? 2 : 1) : (r >= 6 ? 2 : 1)); };
    if (gfx == 0) {
        fcircle(x, y, 16, C(22, 90, 35));
        fcircle(x - 10, y + 4, 10, C(30, 110, 45));
        fcircle(x + 10, y + 5, 10, C(30, 110, 45));
    } else {
        fellipse(x - 14, y + 7, 42, 14, C(0, 12, 0, 62));  // тень на землю
        if (gfx == 2) {  // торчащие прутики у корней
            line((float)(x - 7), (float)(y + 13), (float)(x - 11), (float)(y + 18), 1, C(86, 60, 32));
            line((float)(x + 5), (float)(y + 14), (float)(x + 9), (float)(y + 19), 1, C(86, 60, 32));
        }
        blob(x, y + 1, 16, dk);
        blob(x - 10, y + 5, 10, dk);
        blob(x + 10, y + 6, 10, dk);
        blob(x - 1, y - 1, 14, md);
        blob(x - 10, y + 3, 8, md);
        blob(x + 10, y + 4, 8, natMix(md, dk, 0.4f));
        blob(x - 5, y - 5, 8, lt);
        fcircle(x - 12, y + 1, 4, lt);
        fcircle(x + 7, y - 3, 4, lt);
        fcircle(x - 7, y - 8, 3, hl);
        fcircle(x - 13, y - 1, 2, hl);
        int nl = gfx == 2 ? 9 : 5;  // листики
        for (int k = 0; k < nl; k++) {
            float a = natF(seed, 10 + k) * 6.2832f, rr = natF(seed, 30 + k) * 14;
            int px = x + (int)(cosf(a) * rr), py = y + (int)(sinf(a) * rr * 0.8f);
            frect(px, py, 2, 2, (px < x && py < y) ? hl : dk);
        }
        if (snow) {  // снежок на кусте
            fellipse(x - 9, y - 12, 14, 5, C(238, 246, 252));
            fellipse(x + 3, y - 8, 9, 4, C(226, 238, 246));
        }
    }
    if (ok) {  // ягоды с бликами
        static const int bo[5][2] = {{-5, -4}, {6, -2}, {0, 7}, {-11, 5}, {11, 6}};
        for (auto& o : bo) {
            fcircle(x + o[0], y + o[1], 3, gfx == 0 ? C(200, 30, 70) : C(150, 16, 50));
            if (gfx >= 1) {
                fcircle(x + o[0], y + o[1], 2, C(210, 34, 76));
                frect(x + o[0] - 1, y + o[1] - 1, 1, 1, C(255, 214, 226));
            }
        }
    }
}
static void drawStump(int x, int y, int seed, bool snow) {
    int rw = 9 + (int)(natHash((unsigned)seed) % 4u);  // полуширина пня
    Col bark = C(92, 58, 28), barkD = C(60, 38, 18), barkL = C(126, 84, 46), wood = C(196, 156, 98);
    if (gfx >= 1) fellipse(x - rw, y + 3, 2 * rw + 14, 11, C(0, 12, 0, 60));  // тень
    // корневые лапы
    line((float)(x - rw + 1), (float)(y + 4), (float)(x - rw - 5), (float)(y + 9), 3, barkD);
    line((float)(x + rw - 1), (float)(y + 4), (float)(x + rw + 5), (float)(y + 9), 3, barkD);
    // бок: низ, стенка, свет слева, тень справа
    fellipse(x - rw - 1, y - 1, 2 * rw + 2, 10, barkD);
    fpoly({V(x - rw, y - 5), V(x + rw, y - 5), V(x + rw + 2, y + 4), V(x - rw - 2, y + 4)}, bark);
    fpoly({V(x - rw, y - 5), V(x - rw + 4, y - 5), V(x - rw + 2, y + 4), V(x - rw - 2, y + 4)}, barkL);
    fpoly({V(x + rw - 5, y - 5), V(x + rw, y - 5), V(x + rw + 2, y + 4), V(x + rw - 3, y + 4)}, barkD);
    if (gfx >= 1)
        for (int k = 0; k < 4; k++) {  // бороздки коры
            int bx = x - rw + 4 + k * (rw * 2 - 8) / 3;
            line((float)bx, (float)(y - 4), (float)(bx + (k - 1) / 2), (float)(y + 3), 1, barkD);
        }
    // срез сверху с годовыми кольцами
    fellipse(x - rw, y - 10, 2 * rw, 10, barkD);
    fellipse(x - rw + 1, y - 9, 2 * rw - 2, 8, wood);
    fellipse(x - rw + 3, y - 8, 2 * rw - 6, 6, natShade(wood, -22));
    fellipse(x - rw + 5, y - 7, 2 * rw - 10, 4, natShade(wood, 6));
    if (rw > 9) fellipse(x - 2, y - 6, 4, 2, natShade(wood, -30));
    if (gfx >= 1) {
        line((float)(x - 1), (float)(y - 6), (float)(x + rw - 3), (float)(y - 8), 1, natShade(wood, -50));  // трещинка среза
        if (!snow) {  // мох на боку
            fellipse(x - rw - 1, y - 2, 8, 6, C(56, 104, 42, 220));
            fellipse(x - rw, y - 1, 4, 3, C(92, 146, 66, 220));
        }
    }
    if (gfx == 2 && !snow && natF(seed, 7) > 0.45f) {  // грибочки
        frect(x + rw - 2, y - 1, 2, 5, C(232, 224, 205));
        fellipse(x + rw - 5, y - 4, 8, 5, C(198, 52, 44));
        frect(x + rw - 3, y - 3, 2, 1, C(250, 240, 230));
        frect(x + rw, y - 2, 1, 1, C(250, 240, 230));
    }
    if (snow) {
        fellipse(x - rw, y - 12, 2 * rw, 7, C(240, 248, 252));
        fellipse(x - rw + 3, y - 10, 2 * rw - 6, 4, C(222, 234, 244));
    }
}
// ---------- костёр ----------
static void drawCampfire(int x, int y) {
    float f = clampf(g.fire / 100.0f, 0.0f, 1.0f), tm = g.t;
    bool on = g.fire > 0;
    if (x < -120 || x > W + 120 || y < -160 || y > H + 120) return;
    // выжженная земля, пепел и отсвет на траве
    fellipse(x - 46, y - 14, 92, 42, C(22, 18, 14, 120));
    fellipse(x - 36, y - 10, 72, 32, on ? C(52, 42, 34, 150) : C(92, 90, 86, 170));
    if (on && gfx >= 1) {
        blendMode(SDL_BLENDMODE_ADD);
        for (int k = 0; k < 3; k++) {
            int rr = (int)(34 + 26 * f + k * 16);
            fellipse(x - rr, y - rr * 11 / 20 - 4, 2 * rr, rr * 11 / 10, C(34, 14, 2, (int)((10 + 8 * f) * (1.0f + 0.15f * sinf(tm * 7 + k)))));
        }
        blendMode(SDL_BLENDMODE_BLEND);
    }
    // камни кладки: сначала задние (выше по экрану), потом брёвна и огонь, потом передние
    const int NS = 11;
    auto stoneAt = [&](int i, int& sx0, int& sy0, int& rw, int& rh, Col& cl) {
        float a = i * (6.2832f / NS) + natF(i, 1) * 0.25f;
        sx0 = x + (int)(cosf(a) * (33 + natF(i, 2) * 3));
        sy0 = y + 3 + (int)(sinf(a) * (17 + natF(i, 3) * 2));
        rw = 7 + (int)(natF(i, 4) * 3);
        rh = 5 + (int)(natF(i, 5) * 2);
        int v = (int)(natF(i, 6) * 30);
        cl = C(112 + v, 110 + v, 108 + v);
    };
    auto drawStone = [&](int i) {
        int sx0, sy0, rw, rh;
        Col cl;
        stoneAt(i, sx0, sy0, rw, rh, cl);
        natRock(sx0, sy0, rw, rh, cl);
        if (gfx >= 1) line((float)(sx0 - 1), (float)(sy0 - rh / 2), (float)(sx0 + 2), (float)(sy0 + rh / 3), 1, natShade(cl, -60, 200));  // трещинка
        if (on) {  // тёплый отсвет огня на внутренней стороне камня
            float a = atan2f((float)(y - sy0), (float)(x - sx0));
            fellipse(sx0 + (int)(cosf(a) * rw / 2) - rw / 2, sy0 + (int)(sinf(a) * rh / 2) - rh / 3, rw, max(2, rh * 2 / 3), C(255, 138, 40, (int)(70 * f + 24)));
        }
    };
    for (int i = 0; i < NS; i++) {
        int sx0, sy0, rw, rh;
        Col cl;
        stoneAt(i, sx0, sy0, rw, rh, cl);
        if (sy0 < y + 3) drawStone(i);
    }
    // брёвна: лежат крест-накрест; чем больше огонь, тем больше брёвен
    int nLog = on ? 2 + (int)(f * 3.4f) : 3;
    static const float lgA[5] = {14.0f, 166.0f, 92.0f, 52.0f, 128.0f};
    auto drawLog = [&](int i) {
        float a = lgA[i] * 0.017453f;
        V d(cosf(a), sinf(a) * 0.5f);  // вид сверху-сбоку: вертикальные брёвна выглядят короче
        float len = 25 + (i % 2) * 3, cxl = (float)x + (i - 1) * 2, cyl = (float)(y + 2 - (i >= 2 ? 6 : 0) - (i == 4 ? 3 : 0));
        V p1(cxl - d.x * len, cyl - d.y * len), p2(cxl + d.x * len, cyl + d.y * len);
        int th = 8 - (i >= 3 ? 1 : 0);
        line(p1.x + 2, p1.y + 4, p2.x + 2, p2.y + 4, th, C(0, 0, 0, 80));  // тень бревна
        line(p1.x, p1.y, p2.x, p2.y, th, on ? C(86, 52, 26) : C(48, 38, 32));
        line(p1.x - 1, p1.y - 2, p2.x - 1, p2.y - 2, max(2, th / 3), on ? C(134, 90, 50) : C(76, 64, 56));  // блик коры
        if (gfx >= 1)
            for (int k = -3; k <= 3; k++) {  // засечки коры
                V q(cxl + d.x * k * 7, cyl + d.y * k * 7);
                line(q.x - 1, q.y - th / 2, q.x + 1, q.y + th / 2, 1, C(40, 24, 12, 170));
            }
        // обугленная середина и тлеющая кромка
        line(cxl - d.x * len * 0.45f, cyl - d.y * len * 0.45f, cxl + d.x * len * 0.45f, cyl + d.y * len * 0.45f, th - 2, C(30, 22, 18));
        if (on) {
            int al = (int)((120 + 100 * sinf(tm * 6 + i * 1.9f)) * (0.35f + 0.65f * f));
            line(cxl - d.x * len * 0.4f, cyl - d.y * len * 0.4f - 1, cxl + d.x * len * 0.4f, cyl + d.y * len * 0.4f - 1, 2, C(255, 110, 30, max(0, min(255, al))));
        }
        // торцы: светлый срез с годовыми кольцами
        for (int e = 0; e < 2; e++) {
            V q = e ? p2 : p1;
            int r = th / 2;
            fcircle((int)q.x, (int)q.y, r, C(64, 40, 20));
            fcircle((int)q.x, (int)q.y, max(1, r - 1), on ? C(188, 144, 88) : C(104, 92, 82));
            if (gfx >= 1) fcircle((int)q.x, (int)q.y, max(1, r / 2), on ? C(156, 112, 66) : C(74, 66, 60));
        }
    };
    for (int i = 0; i < nLog; i += 2) drawLog(i);  // задние брёвна — под огнём, передние лягут поверх основания пламени
    // угли: тлеют, мерцают
    int nc = gfx == 0 ? 5 : 10;
    for (int i = 0; i < nc; i++) {
        float a = natF(i, 20) * 6.2832f, rr = natF(i, 21) * 16;
        int px = x + (int)(cosf(a) * rr), py = y + 4 + (int)(sinf(a) * rr * 0.45f);
        int r = 2 + (int)(natF(i, 22) * 2);
        if (on) {
            float fl = 0.5f + 0.5f * sinf(tm * 5 + i * 1.7f);
            fcircle(px, py, r, natMix(C(110, 22, 8), C(255, 150, 40), fl * (0.4f + 0.6f * f)));
            if (gfx >= 1 && fl > 0.7f) frect(px - 1, py - 1, 2, 2, C(255, 232, 150));
        } else {
            fcircle(px, py, r, natF(i, 23) > 0.5f ? C(34, 30, 28) : C(70, 66, 62));  // остывшая зола и угли
        }
    }
    if (on) {
        // многослойные языки пламени
        int nT = 2 + (int)(f * 3.2f);
        int order[5] = {0, 1, 2, 3, 4};
        float mid = (nT - 1) / 2.0f;
        sort(order, order + nT, [&](int a, int b) { return fabsf(a - mid) > fabsf(b - mid); });  // сначала крайние, центральный — впереди
        auto tongue = [&](float bx, float by, float w, float H, float sway, Col c) {
            fpoly({V(bx - w, by), V(bx - w + sway * 0.25f, by - H * 0.30f), V(bx - w * 0.7f + sway * 0.55f, by - H * 0.62f), V(bx + sway * 1.2f, by - H),
                   V(bx + w * 0.7f + sway * 0.55f, by - H * 0.62f), V(bx + w + sway * 0.25f, by - H * 0.30f), V(bx + w, by)}, c);
        };
        for (int oi = 0; oi < nT; oi++) {
            int i = order[oi];
            float bx = x + (i - mid) * (8.0f + 5.0f * f), by = (float)(y + 1 - (fabsf(i - mid) < 0.6f ? 0 : -2));
            float H = (14 + 42 * f) * (0.72f + 0.5f * natF(i, 40)) * (1.0f + 0.12f * sinf(tm * 9 + i * 2.3f));
            if (fabsf(i - mid) > 0.9f) H *= 0.72f;
            float w = 5 + 5 * f, sway = sinf(tm * 4.2f + i * 1.9f) * (3 + 4 * f);
            tongue(bx, by, w, H, sway, C(196, 44, 8, 215));                           // внешний красный язык
            tongue(bx, by, w * 0.78f, H * 0.84f, sway * 0.9f, C(244, 112, 18, 235));  // оранжевый
            tongue(bx, by, w * 0.52f, H * 0.62f, sway * 0.75f, C(255, 190, 56));      // жёлтый
            if (gfx >= 1) tongue(bx, by, w * 0.28f, H * 0.38f, sway * 0.6f, C(255, 244, 190));  // раскалённая сердцевина
        }
        if (gfx >= 1) {  // свечение вокруг пламени
            blendMode(SDL_BLENDMODE_ADD);
            for (int k = 0; k < 3; k++) fcircle(x, y - (int)(14 + 18 * f), (int)((20 + 30 * f) * (1.0f - k * 0.28f)), C(34, 14, 2, (int)(14 + 10 * f)));
            blendMode(SDL_BLENDMODE_BLEND);
        }
    }
    for (int i = 1; i < nLog; i += 2) drawLog(i);
    // передние камни закрывают основание огня
    for (int i = 0; i < NS; i++) {
        int sx0, sy0, rw, rh;
        Col cl;
        stoneAt(i, sx0, sy0, rw, rh, cl);
        if (sy0 >= y + 3) drawStone(i);
    }
    if (on) {
        // искры поднимаются вверх и гаснут
        int ns = gfx == 0 ? 3 : 6 + (int)(f * 9);
        for (int j = 0; j < ns; j++) {
            float ph = fmodf(tm * (0.55f + 0.4f * natF(j, 5)) + natF(j, 6), 1.0f);
            float rise = ph * (34 + 72 * f);
            float dx = sinf(tm * 2.0f + j * 2.1f) * 10 * ph + (natF(j, 7) - 0.5f) * 24 * ph;
            int px = x + (int)dx, py = y - 14 - (int)rise, al = (int)(255 * (1 - ph));
            Col sc = natMix(C(255, 226, 120), C(255, 110, 30), ph);
            sc.a = (Uint8)clampf((float)al, 0.0f, 255.0f);
            frect(px, py, ph < 0.55f ? 2 : 1, ph < 0.55f ? 2 : 1, sc);
            if (gfx == 2 && ph < 0.4f) frect(px, py + 2, 1, 2, C(255, 160, 50, al / 2));  // короткий след
        }
        if (gfx >= 1) {  // лёгкий дымок
            for (int j = 0; j < 3; j++) {
                float ph = fmodf(tm * 0.25f + j * 0.33f, 1.0f);
                fcircle(x + (int)(sinf(tm * 0.8f + j * 2.0f) * 9 * ph), y - 34 - (int)(ph * (50 + 40 * f)), 3 + (int)(ph * 8), C(150, 146, 142, (int)(40 * (1 - ph))));
            }
        }
    }
}

// ---------- озёра и реки ----------
static Col natWater(float t) {  // 0 — у берега (мелко и светло), 1 — центр (глубоко и темно)
    const Col sh = C(112, 178, 208), md = C(58, 120, 200), dp = C(22, 62, 140);
    return t < 0.5f ? natMix(sh, md, t * 2) : natMix(md, dp, (t - 0.5f) * 2);
}
// пучок камыша с рогозом (bx, by — основание; lean — наклон в сторону)
static void natReeds(int bx, int by, int seed, int n, float lean) {
    float tm = g.t;
    static const Col leaf[3] = {C(64, 128, 48), C(44, 100, 40), C(98, 156, 66)};
    if (gfx == 2) fellipse(bx - 10, by - 1, 22, 7, C(8, 36, 30, 80));  // тёмная вода у корней
    for (int i = 0; i < n; i++) {
        float h = 20 + natF(seed, i) * 22;
        float ox = (i - (n - 1) / 2.0f) * 4.0f + (natF(seed, 40 + i) - 0.5f) * 3;
        float sway = sinf(tm * 1.7f + seed * 0.37f + i * 0.9f) * 2.5f;
        float x0 = bx + ox, tx = x0 + lean * h * 0.35f + (i - (n - 1) / 2.0f) * 2.0f + sway, ty = by - h;
        line(x0, (float)by, tx, ty, 1, leaf[i % 3]);
        line(x0 + 1, (float)by, tx + 1, ty, 1, leaf[i % 3]);
        if (natF(seed, 80 + i) > 0.45f) {  // рогоз: коричневая «сосиска» на стебле
            float hx = x0 + (tx - x0) * 0.82f, hy = by + (ty - by) * 0.82f;
            fellipse((int)hx - 2, (int)hy - 5, 4, 10, C(98, 58, 30));
            frect((int)hx - 1, (int)hy - 4, 1, 6, C(142, 94, 54));
            line(hx, hy - 5, tx, ty, 1, C(150, 170, 90));
        }
    }
    for (int k = 0; k < 2; k++)  // короткие изогнутые листья у основания
        line((float)(bx - 3 + k * 6), (float)by, bx - 8 + k * 16 + sinf(tm * 1.7f + k) * 2, (float)(by - 12 - k * 4), 1, leaf[(k + 1) % 3]);
}
static void drawLake(const Lake& l, int idx, V cam) {
    int cx = sx(l.c, cam), cy = sy(l.c, cam), R = l.r;
    if (cx < -R - 50 || cx > W + R + 50 || cy < -R - 70 || cy > H + R + 50) return;
    float tm = g.t;
    int seed = idx * 977 + 31;
    // берег: сочная трава, мокрая земля, полоска песка
    if (gfx >= 1) fcircle(cx, cy, R + 13, C(22, 88, 36));
    fcircle(cx, cy, R + 8, C(96, 84, 54));
    fcircle(cx, cy, R + 4, C(150, 134, 88));
    // глубина воды: слои от светлого мелководья у берега к тёмному центру
    int N = gfx == 0 ? 3 : (gfx == 1 ? 6 : 12);
    for (int k = 0; k < N; k++) {
        float t = N > 1 ? k / (float)(N - 1) : 0.0f;
        fcircle(cx + (int)(R * 0.06f * t), cy + (int)(R * 0.04f * t), (int)(R * (1.0f - 0.80f * t)), natWater(t));
    }
    auto waterAt = [&](float rr) {  // цвет воды на расстоянии rr от центра (как у слоёв выше)
        float tn = clampf((1.0f - rr / R) / 0.80f, 0.0f, 1.0f);
        int k = (int)(tn * (N - 1));
        return natWater(N > 1 ? k / (float)(N - 1) : 0.0f);
    };
    if (gfx >= 1) {
        ocircle(cx, cy, R, gfx == 2 ? 3 : 2, C(190, 226, 242, 150));  // кромка прибоя
        fellipse(cx - (int)(R * 0.62f), cy - (int)(R * 0.62f), (int)(R * 0.75f), (int)(R * 0.26f), C(255, 255, 255, 22));  // отражение неба
        fellipse(cx - (int)(R * 0.50f), cy - (int)(R * 0.52f), (int)(R * 0.45f), (int)(R * 0.13f), C(255, 255, 255, 26));
    }
    if (gfx == 2)  // расходящиеся круги на воде
        for (int k = 0; k < 2; k++) {
            float ph = fmodf(tm * 0.35f + idx * 0.37f + k * 0.5f, 1.0f);
            float a = natF(seed, 700 + k) * 6.2832f, rr = R * 0.30f * natF(seed, 710 + k);
            ocircle(cx + (int)(cosf(a) * rr), cy + (int)(sinf(a) * rr), 4 + (int)(ph * R * 0.22f), 1, C(220, 240, 255, (int)(80 * (1 - ph))));
        }
    // блики: мерцающие полоски света и «крестики» солнца
    int ng = gfx == 0 ? 0 : (gfx == 1 ? R / 20 : R / 9);
    for (int i = 0; i < ng; i++) {
        float a = natF(seed, i) * 6.2832f, rr = R * (0.12f + 0.72f * natF(seed, 100 + i));
        float px = cx + cosf(a) * rr, py = cy + sinf(a) * rr * 0.92f;
        if (px < -20 || px > W + 20 || py < -20 || py > H + 20) continue;  // за экраном блик не считаем
        float ph = sinf(tm * 1.5f + i * 1.9f);
        int al = (int)clampf(60 + 110 * ph, 0.0f, 170.0f);
        if (al <= 8) continue;
        float len = 5 + natF(seed, 200 + i) * 8;
        line(px - len, py, px + len, py, 1, C(226, 242, 255, al));
        line(px - len * 0.5f, py + 3, px + len * 0.6f, py + 3, 1, C(226, 242, 255, al / 2));
        if (gfx == 2 && i % 4 == 0 && ph > 0.5f) {
            line(px - 4, py, px + 4, py, 1, C(255, 255, 255, 230));
            line(px, py - 4, px, py + 4, 1, C(255, 255, 255, 230));
        }
    }
    // кувшинки: листья с вырезом и цветки
    int nl = gfx == 0 ? 0 : max(2, R / 32);
    for (int i = 0; i < nl; i++) {
        float a = natF(seed, 300 + i) * 6.2832f, rr = R * (0.50f + 0.30f * natF(seed, 330 + i));
        int pr = 8 + (int)(natF(seed, 360 + i) * 5);
        int px = cx + (int)(cosf(a) * rr), py = cy + (int)(sinf(a) * rr * 0.92f + sinf(tm * 1.1f + i * 2.0f) * 1.2f);
        if (px < -30 || px > W + 30 || py < -30 || py > H + 30) continue;  // кувшинка вне экрана
        Col wc = waterAt(rr);
        fcircle(px + 1, py + 2, pr, natShade(wc, -30, 150));  // тень на воде
        fcircle(px, py, pr, C(30, 112, 50));
        fcircle(px - 1, py - 1, pr - 2, C(54, 150, 68));
        float na = natF(seed, 380 + i) * 6.2832f;  // вырез листа
        fpoly({V((float)px, (float)py), V(px + cosf(na - 0.22f) * (pr + 2), py + sinf(na - 0.22f) * (pr + 2)),
               V(px + cosf(na + 0.22f) * (pr + 2), py + sinf(na + 0.22f) * (pr + 2))}, wc);
        for (int k = 0; k < 3; k++) {
            float va = na + 1.0f + k * 1.7f;
            line((float)px, (float)py, px + cosf(va) * (pr - 2), py + sinf(va) * (pr - 2), 1, C(36, 118, 54));
        }
        if (natF(seed, 400 + i) > 0.5f) {  // цветок
            for (int k = 0; k < 5; k++) fcircle(px + (int)(cosf(k * 1.2566f) * 3), py + (int)(sinf(k * 1.2566f) * 3), 2, C(246, 186, 210));
            fcircle(px, py, 2, C(252, 224, 96));
        }
    }
    // камыши и рогоз по берегу
    int nr = gfx == 0 ? max(2, R / 40) : (gfx == 1 ? R / 11 : R / 7);
    for (int i = 0; i < nr; i++) {
        float a = natF(seed, 500 + i) * 6.2832f, rr = R + 1 + natF(seed, 540 + i) * 5;
        {
            int rx = cx + (int)(cosf(a) * rr), ry = cy + (int)(sinf(a) * rr * 0.96f);
            if (rx < -60 || rx > W + 60 || ry < -90 || ry > H + 60) continue;  // камыш вне экрана
        }
        natReeds(cx + (int)(cosf(a) * rr), cy + (int)(sinf(a) * rr * 0.96f), seed * 131 + i, 3 + (int)(natF(seed, 580 + i) * 3), cosf(a) * 0.8f);
    }
}

// ---------- входы в пещеры: скальная арка ----------
static void drawCaveEntrance(V c, V cam, int R, Col rock, int seed, bool mossy) {
    int cx = sx(c, cam), cy = sy(c, cam);
    if (cx < -R - 70 || cx > W + R + 70 || cy < -R - 70 || cy > H + R + 70) return;
    bool snow = c.y < SNOW_Y;
    float s = R / 48.0f;
    auto S = [&](float v) { return (int)(v * s); };
    Col rd = natShade(rock, -46), rm = natShade(rock, -16), rl = natShade(rock, 14), rh = natShade(rock, 40);
    const float DEG = 0.017453f;
    fellipse(cx - R + S(2), cy + S(10), 2 * R + S(26), S(46), C(0, 0, 0, 74));  // тень скалы на земле
    // скальный массив: купол из трёх слоёв (тёмный, средний, светлый)
    auto dome = [&](float rx, float ry, float ox, float oy, Col col) {
        vector<V> pts;
        float baseY = cy + S(30) + oy;
        for (int a = 180; a <= 360; a += 15) pts.push_back(V(cx + ox + cosf(a * DEG) * rx, baseY + sinf(a * DEG) * ry));
        pts.push_back(V(cx + ox + rx - S(3), baseY + S(5)));
        pts.push_back(V(cx + ox + rx * 0.3f, baseY + S(7)));
        pts.push_back(V(cx + ox - rx * 0.4f, baseY + S(6)));
        pts.push_back(V(cx + ox - rx + S(2), baseY + S(5)));
        fpoly(pts, col);
    };
    dome(S(56), S(82), 0, 0, rd);
    dome(S(52), S(77), -S(2), -S(1), rm);
    if (gfx >= 1) dome(S(40), S(62), -S(8), -S(7), rl);
    if (gfx == 2)  // слои породы
        for (int j = 0; j < 5; j++) {
            float yy = cy - S(34) + j * S(13) + (natF(seed, j) - 0.5f) * 3;
            float t = (yy - (cy + S(30))) / (float)S(82);
            float hw = S(54) * sqrtf(max(0.0f, 1 - t * t)) * 0.9f;
            line(cx - hw, yy, cx + hw, yy + (natF(seed, 10 + j) - 0.5f) * 6, 1, natShade(rd, -8, 110));
        }
    // арка: проём — верхний полуэллипс и прямые стенки
    float arcY = (float)(cy - S(4)), rx = (float)S(27), ry = (float)S(30), baseY = (float)(cy + S(28));
    auto archPoly = [&](float rxx, float ryy, float dy, Col col) {
        vector<V> pts;
        for (int a = 180; a <= 360; a += 15) pts.push_back(V(cx + cosf(a * DEG) * rxx, arcY + dy + sinf(a * DEG) * ryy));
        pts.push_back(V(cx + rxx, baseY));
        pts.push_back(V(cx - rxx, baseY));
        fpoly(pts, col);
    };
    // валуны по краю арки
    int nb = gfx == 0 ? 5 : 9;
    for (int i = 0; i < nb; i++) {
        float a = (190 + i * (160.0f / (nb - 1))) * DEG;
        int bx = cx + (int)(cosf(a) * (rx + S(8))), by = (int)(arcY + sinf(a) * (ry + S(8)));
        int bw = S(8 + natF(seed, 20 + i) * 4), bh = S(6 + natF(seed, 30 + i) * 3);
        natRock(bx, by, bw, bh, natF(seed, 40 + i) > 0.5f ? rl : rm);
    }
    natRock(cx - (int)rx - S(9), (int)baseY - S(4), S(11), S(9), rm);  // каменные «ноги» арки
    natRock(cx + (int)rx + S(9), (int)baseY - S(4), S(11), S(9), rl);
    archPoly(rx + S(4), ry + S(4), 0, rm);                // освещённая кромка проёма
    archPoly(rx, ry, 0, C(34, 28, 30));                   // тень внутри — внешний слой
    archPoly(rx * 0.82f, ry * 0.86f, (float)S(2), C(16, 13, 16));
    archPoly(rx * 0.58f, ry * 0.68f, (float)S(5), C(5, 4, 7));
    if (gfx >= 1) {
        fellipse(cx - (int)(rx * 0.7f), (int)baseY - S(9), (int)(rx * 1.4f), S(9), C(52, 46, 42, 110));  // слабо видимый пол
        fellipse(cx - (int)rx, (int)baseY - S(2), (int)(2 * rx), S(11), C(0, 0, 0, 120));              // тень, падающая из проёма наружу
        vector<V> lip;  // блик на верхней левой кромке
        for (int a = 190; a <= 270; a += 10) lip.push_back(V(cx + cosf(a * DEG) * (rx + S(2)), arcY + sinf(a * DEG) * (ry + S(2))));
        polyline(lip, 2, natShade(rh, 0, 210));
    }
    natRock(cx, cy - S(36), S(9), S(6), rh);  // замковый камень
    // трещины на скале
    int ncr = gfx == 0 ? 0 : (gfx == 1 ? 3 : 5);
    for (int i = 0; i < ncr; i++) {
        float a = (210 + i * (120.0f / max(1, ncr - 1))) * DEG;
        V dir(cosf(a), sinf(a)), perp(-dir.y, dir.x);
        V p = V(cx + dir.x * (rx + S(7)), arcY + dir.y * (ry + S(7)));
        for (int k = 0; k < 3; k++) {
            V q = p + dir * (float)S(3.5f + natF(seed, 50 + i * 4 + k) * 2) + perp * ((natF(seed, 80 + i * 4 + k) - 0.5f) * 4.0f);
            line(p.x, p.y, q.x, q.y, 1, C(24, 20, 22, 210));
            line(p.x + 1, p.y + 1, q.x + 1, q.y + 1, 1, natShade(rl, 20, 90));
            if (k == 1 && gfx == 2) line(q.x, q.y, q.x + perp.x * 3, q.y + perp.y * 3 + 2, 1, C(24, 20, 22, 190));
            p = q;
        }
    }
    // камни вокруг и у подножия
    int ns = gfx == 0 ? 3 : 8;
    for (int j = 0; j < ns; j++) {
        float a = natF(seed, 120 + j) * 3.1416f, rr = R + S(2 + natF(seed, 140 + j) * 14);
        int px = cx + (int)(cosf(a * 2 - 1.5708f) * rr * 1.15f), py = cy + S(26) + (int)(sinf(a) * S(12));
        natRock(px, py, S(3 + natF(seed, 160 + j) * 4), S(2 + natF(seed, 180 + j) * 3), natF(seed, 200 + j) > 0.5f ? rm : rock);
    }
    if (mossy && gfx >= 1 && !snow) {  // мох на верхушке
        fellipse(cx - S(26), cy - S(46), S(18), S(6), C(54, 108, 46, 200));
        fellipse(cx + S(6), cy - S(50), S(14), S(5), C(70, 126, 54, 200));
        fellipse(cx - S(40), cy - S(22), S(9), S(5), C(54, 108, 46, 190));
    }
    if (snow) {  // снег на скале
        fellipse(cx - S(30), cy - S(50), S(34), S(11), C(240, 248, 252));
        fellipse(cx + S(8), cy - S(46), S(22), S(8), C(228, 240, 248));
        fellipse(cx - S(46), cy - S(24), S(14), S(7), C(236, 245, 250));
    }
}

static void drawRivers(V cam) {
    const Col oc = C(34, 104, 184), sand = C(226, 208, 150);
    const Col shal = C(104, 168, 210), mid = C(52, 112, 196), deep = C(32, 82, 164);
    int step = gfx == 0 ? 32 : 22;
    float tm = g.t;
    // проходы: 0 песок, 1 мокрый песок, 2 вода у берега, 3 глубже, 4 самое глубокое русло, 5 блики, 6 камыши на берегах
    for (int pass = 0; pass < 7; pass++) {
        if ((pass == 1 || pass >= 5) && gfx == 0) continue;
        if (pass == 4 && gfx < 2) continue;
        int ri = -1;
        for (auto& rv : RIVERS) {
            ri++;
            for (size_t i = 0; i + 1 < rv.size(); i++) {
                V a = rv[i], b = rv[i + 1];
                int x1 = sx(a, cam), y1 = sy(a, cam), x2 = sx(b, cam), y2 = sy(b, cam);
                if (max(x1, x2) < -120 || min(x1, x2) > W + 120 || max(y1, y2) < -120 || min(y1, y2) > H + 120) continue;
                int n = max(1, (int)(vdist(a, b) / step));
                V dir = vnorm(b - a), nrm(-dir.y, dir.x);
                for (int k = 0; k <= n; k++) {
                    if (pass >= 5 && k == n) continue;  // конец отрезка совпадает с началом следующего
                    V q = a + (b - a) * (k / (float)n);
                    int cx = sx(q, cam), cy = sy(q, cam);
                    if (cx < -90 || cx > W + 90 || cy < -90 || cy > H + 90) continue;
                    float e = coastE(q);  // < 0 — уже в океане
                    float kk = clampf(1 - (e + 40) / (BEACH + 40.0f), 0.0f, 1.0f);  // 0 река, 1 океан
                    int wd = (int)(RIVER_W * (1 + 0.6f * kk));  // устье расширяется
                    int sd = ri * 1013 + (int)i * 37 + k * 7;
                    if (pass == 0) {
                        if (e > 0) fcircle(cx, cy, wd / 2 + 16, sand);
                    } else if (pass == 1) {
                        if (e > 0) fcircle(cx, cy, wd / 2 + 7, C(196, 178, 124));
                    } else if (pass == 2) {
                        fcircle(cx, cy, wd / 2, natMix(shal, oc, kk));  // мелко у берега, у устья сливается с морем
                    } else if (pass == 3) {
                        fcircle(cx, cy, (int)(wd * 0.5f * 0.64f), natMix(mid, oc, kk));
                    } else if (pass == 4) {
                        fcircle(cx, cy, (int)(wd * 0.5f * 0.34f), natMix(deep, oc, kk));
                    } else if (pass == 5) {  // блики бегут по течению
                        if (kk < 0.6f && natF(sd, 0) > 0.4f) {
                            float px = cx + (natF(sd, 1) - 0.5f) * wd * 0.5f, py = cy + (natF(sd, 2) - 0.5f) * wd * 0.5f;
                            int al = (int)clampf(50 + 110 * sinf(tm * 2.0f + sd * 0.7f), 0.0f, 160.0f);
                            if (al > 10) {
                                line(px - dir.x * 6, py - dir.y * 6, px + dir.x * 6, py + dir.y * 6, 1, C(230, 244, 255, al));
                                if (gfx == 2) line(px - dir.x * 3 + 4, py - dir.y * 3 + 4, px + dir.x * 3 + 4, py + dir.y * 3 + 4, 1, C(230, 244, 255, al / 2));
                            }
                        }
                    } else if (kk < 0.35f && e > 40 && natF(sd, 5) > (gfx == 1 ? 0.90f : 0.82f)) {  // камыши у берега
                        float side = natF(sd, 6) > 0.5f ? 1.0f : -1.0f;
                        V bp = q + nrm * (side * (RIVER_W / 2 + 4));
                        natReeds(sx(bp, cam), sy(bp, cam), sd, 3, nrm.x * side * 0.7f);
                    }
                }
            }
        }
    }
    for (auto& d : g.riverPeb) {  // камешки на берегу и в воде
        int x = sx(d.p, cam), y = sy(d.p, cam);
        if (x < -20 || x > W + 20 || y < -20 || y > H + 20) continue;
        if (d.a == 0) {
            fcircle(x, y, d.r, C(128, 126, 122));
            fcircle(x - 1, y - 1, max(1, d.r - 2), C(166, 163, 157));
        } else {
            fellipse(x - d.r, y - d.r / 2, 2 * d.r, d.r + 1, C(84, 128, 172));
            fellipse(x - d.r / 2, y - d.r / 2, d.r, max(1, d.r / 2), C(120, 160, 198));
        }
    }
}
// ---------- лёд на реках и озёрах зимнего биома ----------
static void drawIceLake(const Lake& l, int idx, V cam) {
    int cx = sx(l.c, cam), cy = sy(l.c, cam), R = l.r;
    if (l.c.y - R >= SNOW_Y || coastE(l.c) <= 0) return;
    if (cx < -R - 50 || cx > W + R + 50 || cy < -R - 70 || cy > H + R + 50) return;
    int seed = idx * 977 + 5311;
    for (auto& a : g.an)  // рыбы плавают подо льдом и видны сквозь него
        if (a.kind == K_FISH && a.lake == idx) drawAnimal(a, cam);
    fcircle(cx, cy, R + 3, C(150, 190, 220));          // кромка
    fcircle(cx, cy, R, C(196, 226, 244, 228));         // сам лёд (полупрозрачный)
    if (gfx >= 1) {
        fcircle(cx - R / 14, cy - R / 18, (int)(R * 0.74f), C(216, 238, 252, 110));
        fellipse(cx - (int)(R * 0.62f), cy - (int)(R * 0.62f), (int)(R * 0.75f), (int)(R * 0.24f), C(255, 255, 255, 60));
        ocircle(cx, cy, R, 2, C(244, 251, 255, 210));
        int nl = gfx == 2 ? R / 7 : R / 16;
        for (int i = 0; i < nl; i++) {  // тонкие прожилки и трещинки в толще льда
            float a1 = natF(seed, i) * 6.2832f, a2 = a1 + 1.2f + natF(seed, 50 + i) * 2.4f;
            float r1 = R * (0.15f + 0.8f * natF(seed, 100 + i)), r2 = R * (0.15f + 0.8f * natF(seed, 150 + i));
            float x1 = cx + cosf(a1) * r1, y1 = cy + sinf(a1) * r1, x2 = cx + cosf(a2) * r2, y2 = cy + sinf(a2) * r2;
            line(x1, y1, x2, y2, 1, C(255, 255, 255, 70));
            if (i % 2 == 0) line(x1 + 1, y1 + 1, x2 + 1, y2 + 1, 1, C(110, 150, 190, 55));
        }
    }
}
static void drawIceRivers(V cam) {
    int step = gfx == 0 ? 26 : 16;
    for (int pass = 0; pass < 3; pass++) {
        if (pass == 2 && gfx == 0) continue;
        int ri = -1;
        for (auto& rv : RIVERS) {
            ri++;
            for (size_t i = 0; i + 1 < rv.size(); i++) {
                V a = rv[i], b = rv[i + 1];
                if (min(a.y, b.y) >= SNOW_Y) continue;
                int x1 = sx(a, cam), y1 = sy(a, cam), x2 = sx(b, cam), y2 = sy(b, cam);
                if (max(x1, x2) < -120 || min(x1, x2) > W + 120 || max(y1, y2) < -120 || min(y1, y2) > H + 120) continue;
                int n = max(1, (int)(vdist(a, b) / step));
                for (int k = 0; k <= n; k++) {
                    V q = a + (b - a) * (k / (float)n);
                    if (q.y >= SNOW_Y) continue;
                    float e = coastE(q);
                    if (e <= 0) continue;  // устье в океане не замерзает
                    int cx = sx(q, cam), cy = sy(q, cam);
                    if (cx < -90 || cx > W + 90 || cy < -90 || cy > H + 90) continue;
                    float kk = clampf(1 - (e + 40) / (BEACH + 40.0f), 0.0f, 1.0f);
                    int wd = (int)(RIVER_W * (1 + 0.6f * kk));
                    int sd = ri * 1013 + (int)i * 37 + k * 7;
                    if (pass == 0) fcircle(cx, cy, wd / 2 + 3, C(150, 190, 220));
                    else if (pass == 1) fcircle(cx, cy, wd / 2, C(198, 228, 246));
                    else if (natF(sd, 3) > 0.45f) {  // светлые прожилки вдоль течения
                        float ox = (natF(sd, 4) - 0.5f) * wd * 0.6f, oy = (natF(sd, 5) - 0.5f) * wd * 0.6f;
                        line(cx + ox - 7, cy + oy, cx + ox + 7, cy + oy + (natF(sd, 6) - 0.5f) * 6, 1, C(255, 255, 255, 120));
                    }
                }
            }
        }
    }
}
static void drawIceCracks(V cam) {
    for (auto& c : g.cracks) {
        int cx = sx(c.p, cam), cy = sy(c.p, cam);
        if (cx < -60 || cx > W + 60 || cy < -60 || cy > H + 60) continue;
        float u = clampf(c.age / c.life, 0.0f, 1.0f);
        float fade = 1.0f - clampf((u - 0.2f) / 0.8f, 0.0f, 1.0f);
        fade = fade * fade * (3 - 2 * fade);                         // плавное исчезновение
        float grow = clampf(c.age / 0.14f, 0.0f, 1.0f);              // трещина быстро «разбегается»
        int al = (int)(235 * fade);
        if (al <= 3) continue;
        fcircle(cx, cy, 3, C(255, 255, 255, al / 2));
        for (int i = 0; i < c.n; i++) {
            V d1(cosf(c.a[i]), sinf(c.a[i])), d2(cosf(c.a[i] + c.bend[i]), sinf(c.a[i] + c.bend[i]));
            float L = c.l[i] * grow;
            V p1 = V((float)cx, (float)cy) + d1 * (L * 0.55f), p2 = p1 + d2 * (L * 0.45f);
            line((float)cx + 1, (float)cy + 1, p1.x + 1, p1.y + 1, 2, C(58, 98, 140, al * 6 / 10));
            line(p1.x + 1, p1.y + 1, p2.x + 1, p2.y + 1, 2, C(58, 98, 140, al * 6 / 10));
            line((float)cx, (float)cy, p1.x, p1.y, 2, C(246, 252, 255, al));
            line(p1.x, p1.y, p2.x, p2.y, 1, C(246, 252, 255, al));
            if (i % 2 == 0) {  // боковой отросток
                V d3(cosf(c.a[i] + 0.9f), sinf(c.a[i] + 0.9f));
                line(p1.x, p1.y, p1.x + d3.x * L * 0.28f, p1.y + d3.y * L * 0.28f, 1, C(236, 246, 255, al * 8 / 10));
            }
        }
    }
}
static void drawIce(V cam) {
    drawIceRivers(cam);
    for (int li = 0; li < 6; li++) drawIceLake(LAKES[li], li, cam);
    drawIceCracks(cam);
}
// разбитый вертолёт (вид сверху)
static void drawHeli(int cx, int cy, float s) {
    auto I = [&](float v) { return (int)(v * s); };
    int th = max(2, I(6));
    fellipse(cx - I(75), cy - I(26), I(160), I(72), C(20, 16, 12, 120));
    fpoly({V(cx - I(50), cy - I(9)), V(cx - I(160), cy - I(4)), V(cx - I(160), cy + I(5)), V(cx - I(50), cy + I(10))}, C(70, 78, 70));
    fpoly({V(cx - I(160), cy - I(4)), V(cx - I(172), cy - I(26)), V(cx - I(152), cy - I(26)), V(cx - I(146), cy - I(4))}, C(90, 98, 90));
    fellipse(cx - I(62), cy - I(30), I(126), I(60), C(78, 88, 78));
    fellipse(cx + I(10), cy - I(24), I(56), I(48), C(120, 160, 178));
    line((float)(cx + I(14)), (float)(cy - I(22)), (float)(cx + I(40)), (float)(cy + I(8)), 2, C(230, 240, 245));
    line((float)(cx + I(30)), (float)(cy - I(18)), (float)(cx + I(26)), (float)(cy + I(14)), 2, C(230, 240, 245));
    line((float)(cx - I(20)), (float)cy, (float)(cx + I(95)), (float)(cy - I(44)), th, C(50, 52, 56));
    line((float)(cx + I(95)), (float)(cy - I(44)), (float)(cx + I(120)), (float)(cy - I(30)), th, C(50, 52, 56));
    line((float)(cx - I(20)), (float)cy, (float)(cx - I(70)), (float)(cy + I(60)), th, C(50, 52, 56));
    fcircle(cx - I(20), cy, max(3, I(10)), C(35, 36, 40));
    line((float)(cx - I(50)), (float)(cy + I(34)), (float)(cx + I(40)), (float)(cy + I(40)), max(2, I(4)), C(40, 40, 44));
    fcircle(cx + I(30), cy + I(24), I(22), C(26, 22, 20, 170));
}

// многоугольник в мировых координатах (сдвиг на камеру)
static void drawPolyW(const vector<V>& poly, V cam, Col c) {
    if (poly.size() < 3) return;
    static vector<V> tmp;
    tmp.resize(poly.size());
    float mnx = 1e9f, mxx = -1e9f, mny = 1e9f, mxy = -1e9f;
    for (size_t i = 0; i < poly.size(); i++) {
        tmp[i] = V(poly[i].x - cam.x, poly[i].y - cam.y);
        mnx = min(mnx, tmp[i].x);
        mxx = max(mxx, tmp[i].x);
        mny = min(mny, tmp[i].y);
        mxy = max(mxy, tmp[i].y);
    }
    if (mxx < 0 || mnx > W || mxy < 0 || mny > H) return;
    fpoly(tmp, c);
}
// белая полоса пены вдоль контура (рисуются только видимые отрезки)
static void drawFoamW(const vector<V>& poly, V cam) {
    for (size_t i = 0; i < poly.size(); i++) {
        V a = poly[i] - cam, b = poly[(i + 1) % poly.size()] - cam;
        if ((a.x < -80 && b.x < -80) || (a.x > W + 80 && b.x > W + 80) || (a.y < -80 && b.y < -80) || (a.y > H + 80 && b.y > H + 80)) continue;
        line(a.x, a.y, b.x, b.y, 6, C(205, 232, 250));
    }
}
// пальма и коряга для островков
static void drawPalm(int x, int y, int seed) { drawPalmD(x, y, seed); }
static void drawDriftwood(int x, int y, int seed) { drawDriftwoodD(x, y, seed); }
static void drawOverworld(V cam) {
    frect(0, 0, W + 500, H + 500, C(14, 56, 128));
    drawPolyW(POLY_SHALLOW, cam, C(34, 104, 184));  // мелководье вокруг острова
    for (int k = 0; k < N_ISLETS; k++) drawPolyW(ISL_SHALLOW[k], cam, C(34, 104, 184));
    for (auto& wv : g.waves) {  // редкие волны в океане
        int wx = sx(wv.p, cam), wy = sy(wv.p, cam), al = (int)(200 * sinf(3.14159265f * wv.age / wv.life));
        if (wx < -80 || wx > W + 80 || wy < -60 || wy > H + 60) continue;
        for (int j = 0; j < 3; j++) {
            V pts[9];
            for (int i = 0; i <= 8; i++) pts[i] = V((float)(wx - 48 + i * 12), wy + j * 12 + sinf(i * 0.9f + wv.age * 2 + j) * 5);
            polylineN(pts, 9, 3, C(235, 246, 255, al));
        }
    }
    drawPolyW(POLY_SAND, cam, C(232, 214, 152));   // песок вдоль всего берега
    drawPolyW(POLY_GRASS, cam, C(30, 110, 40));    // трава
    drawPolyW(POLY_SNOW, cam, C(225, 235, 245));   // зимний биом на севере
    for (int k = 0; k < N_ISLETS; k++) drawPolyW(ISL_SAND[k], cam, C(232, 214, 152));
    drawFoamW(POLY_SAND, cam);                      // белая пена прибоя
    for (int k = 0; k < N_ISLETS; k++) drawFoamW(ISL_SAND[k], cam);
    for (auto& d : g.deadSharks) {
        int x = sx(d.p, cam), y = sy(d.p, cam);
        if (x > -100 && x < W + 100 && y > -100 && y < H + 100) drawDeadShark(x, y, d.a);
    }
    for (auto& d : g.isletDeco) {  // пальмы и коряги островков
        int x = sx(d.p, cam), y = sy(d.p, cam);
        if (x < -80 || x > W + 80 || y < -120 || y > H + 80) continue;
        if (d.a == 0) drawPalm(x, y, d.r);
        else drawDriftwood(x, y, d.r);
    }
    for (auto& r : g.bigRocks) {
        int x = sx(r.p, cam), y = sy(r.p, cam), rr = r.r;
        if (x < -rr - 20 || x > W + rr + 20 || y < -rr - 20 || y > H + rr + 20) continue;
        Col under = inBeach(r.p) ? C(196, 176, 120) : (r.p.y < SNOW_Y ? C(186, 199, 214) : C(20, 84, 30));  // подложка под цвет биома
        fellipse(x - rr - 4, y + rr / 3, 2 * rr + 8, rr, under);
        drawBoulderD(x, y, rr, r.a, natSeed(r.p), r.p.y < SNOW_Y, !inBeach(r.p) && r.p.y >= SNOW_Y);
    }
    for (auto& sh : g.shells) {
        int x = sx(sh.p, cam), y = sy(sh.p, cam);
        if (x < -20 || x > W + 20 || y < -20 || y > H + 20) continue;
        Col sc[4] = {C(245, 215, 205), C(240, 235, 225), C(235, 190, 170), C(220, 200, 230)};
        fcircle(x, y, sh.r, sc[sh.a]);
        for (int k = -1; k <= 1; k++) line(x, y + sh.r / 2, x + k * sh.r, y - sh.r, 1, C(190, 150, 140));
    }
    drawRivers(cam);
    for (int li = 0; li < 6; li++) drawLake(LAKES[li], li, cam);
    drawIce(cam);  // лёд на реках и озёрах зимнего биома
    drawYacht(cam);
    drawShoreContainers(cam);
    for (auto& c : g.wchests) {
        if (c.got) continue;
        int chx = sx(c.p, cam), chy = sy(c.p, cam);
        if (chx > -160 && chx < W + 160 && chy > -160 && chy < H + 160) drawChestAt(chx, chy, c);
    }
    int cx = sx(CRATER_P, cam), cy = sy(CRATER_P, cam);
    if (cx > -CRATER_R - 60 && cx < W + CRATER_R + 60 && cy > -CRATER_R - 60 && cy < H + CRATER_R + 60) {
        fcircle(cx, cy, CRATER_R + 24, C(150, 122, 84));  // большая воронка: насыпь, склоны и дно
        fcircle(cx, cy, CRATER_R + 6, C(118, 88, 58));
        for (int i = 0; i <= 6; i++) {
            float t = i / 6.0f;
            fcircle(cx, cy + (int)(t * 16), (int)(CRATER_R * (1 - t * 0.78f)), C((int)(112 - 80 * t), (int)(82 - 60 * t), (int)(52 - 38 * t)));
        }
        drawHeli(cx - 4, cy + 22, 0.55f);  // на дне — разбитый вертолёт
        for (int i = 0; i < 18; i++) {
            float an = i * 0.349f, rr = (float)(CRATER_R + 14 + (i % 3) * 5);
            fcircle(cx + (int)(cosf(an) * rr), cy + (int)(sinf(an) * rr), 6 + (i % 4) * 2, C(118 + (i % 3) * 10, 114, 108));
        }
        ocircle(cx, cy, CRATER_R, 4, C(60, 44, 30));
    }
    int px = sx(PLANE_P, cam), py = sy(PLANE_P, cam);
    if (px > -160 && px < W + 160 && py > -160 && py < H + 160) drawPlaneWreck1(px, py);
    int qx = sx(PLANE2_P, cam), qy = sy(PLANE2_P, cam);
    if (qx > -130 && qx < W + 130 && qy > -130 && qy < H + 130) drawPlaneWreck2(qx, qy);
    {  // входы в пещеры: скальные арки
        int ci = 0;
        for (auto& c : CAVES_P) drawCaveEntrance(c, cam, 48, C(112, 112, 116), 11 + 37 * (ci++), true);
        drawCaveEntrance(CRATER_CAVE_P, cam, 48, C(140, 100, 78), 91, false);
        drawCaveEntrance(CAVE4_P, cam, 38, C(138, 112, 92), 133, true);
    }
    for (auto& m : MOUNTAINS) {
        int mx = sx(m.c, cam), my = sy(m.c, cam);
        if (mx + 300 * m.k < 0 || mx - 300 * m.k > W || my + 220 * m.k < 0 || my - 260 * m.k > H) continue;
        drawMountain(mx, my, m.k);
    }
    for (auto& vc : VILLAGES) {
        fcircle(sx(vc, cam), sy(vc, cam), 14, C(60, 40, 25));
        fcircle(sx(vc, cam), sy(vc, cam), 8, C(230, 120, 20));
    }
    if (gfx >= 1)
        for (auto& st : g.stones) {
            int x = sx(st, cam), y = sy(st, cam);
            if (x > -20 && x < W + 20 && y > -20 && y < H + 20) {
                fcircle(x, y, 5, C(130, 130, 135));
                fcircle(x + 8, y + 3, 4, C(105, 105, 112));
                fcircle(x - 6, y + 4, 3, C(150, 150, 156));
            }
        }
    if (gfx >= 1)
        for (auto& tw : g.twigs) {  // веточки на земле
            int x = sx(tw.p, cam), y = sy(tw.p, cam);
            if (x < -30 || x > W + 30 || y < -30 || y > H + 30) continue;
            V d = vrot(V((float)tw.r, 0), (float)tw.a), f = vrot(V(tw.r * 0.55f, 0), (float)tw.a + 40);
            line(x - d.x, y - d.y, x + d.x, y + d.y, 3, C(96, 66, 36));
            line((float)x, (float)y, x + f.x, y + f.y, 2, C(110, 78, 44));
        }
    for (auto& st : g.stumps) {  // пеньки
        int x = sx(st.p, cam), y = sy(st.p, cam);
        if (x < -40 || x > W + 40 || y < -40 || y > H + 40) continue;
        drawStump(x, y, st.a, st.p.y < SNOW_Y);
    }
    for (auto& bu : g.bushes) {
        int x = sx(bu.p, cam), y = sy(bu.p, cam);
        if (x > -34 && x < W + 34 && y > -34 && y < H + 34) drawBush(x, y, bu.ok, bu.p.y < SNOW_Y, natSeed(bu.p));
    }
    for (auto& ac : g.acornList) {
        if (!ac.ok) continue;
        int x = sx(ac.p, cam), y = sy(ac.p, cam);
        if (x < -20 || x > W + 20 || y < -20 || y > H + 20) continue;
        drawAcornD(x, y);
    }
    // видимые деревья отбираем один раз за кадр (с запасом по краям экрана), дальше рисуем слоями
    struct VisTree {
        int x, y, seed;
        bool snow;
    };
    static vector<VisTree> visTrees;
    visTrees.clear();
    for (auto& tr : g.trees) {
        int x = sx(tr, cam), y = sy(tr, cam);
        if (x > -70 && x < W + 70 && y > -60 && y < H + 60) visTrees.push_back({x, y, natSeed(tr), tr.y < SNOW_Y});
    }
    if (gfx >= 1)  // падающие тени деревьев лежат на земле — под хижинами, животными и кронами
        for (auto& vt : visTrees) drawTreeShadow(vt.x, vt.y, vt.snow);
    for (auto& h : g.huts) drawHut(h, cam);
    drawCampfire(sx(FIRE_P, cam), sy(FIRE_P, cam));
    for (auto& a : g.an) {
        if (a.kind == K_FISH && iceAt(a.p)) continue;  // рыб подо льдом рисует слой льда
        drawAnimal(a, cam);
    }
    for (auto& vt : visTrees)  // слой стволов
        if (vt.x > -40 && vt.x < W + 40 && vt.y > -40 && vt.y < H + 40) drawTreeTrunk(vt.x, vt.y, vt.snow, vt.seed);
    for (auto& vt : visTrees)  // слой крон
        if (vt.x > -40 && vt.x < W + 40 && vt.y > -40 && vt.y < H + 40) drawTreeCrown(vt.x, vt.y, vt.snow, vt.seed);
    for (auto& s : g.sharks) drawShark(s, cam);
    float ph = fmodf(g.day, 90.0f);
    if (ph < 24) {  // самолёт летит в мире и не зависит от того, куда ты идёшь
        int fx = (int)(MAP_MIN - 600 + (MAP_MAX - MAP_MIN + 1200) * ph / 24.0f - cam.x), fy = (int)(H * 0.22f);
        Col sc = C(20, 50, 28);
        frect(fx - 60, fy - 6, 120, 12, sc);
        fpoly({V(fx - 5, fy), V(fx - 35, fy - 48), V(fx - 18, fy - 48), V(fx + 25, fy)}, sc);
        fpoly({V(fx - 5, fy), V(fx - 35, fy + 48), V(fx - 18, fy + 48), V(fx + 25, fy)}, sc);
        fpoly({V(fx - 60, fy), V(fx - 75, fy - 20), V(fx - 62, fy - 20), V(fx - 45, fy)}, sc);
    }
}


// ---------- рисунки-подсказки, лаборатория, пещеры ----------
static void drawKid(int cx, int cy, int k, bool mask = false) {
    int hy = cy - k / 2 - k / 3, w2 = max(3, k / 6);
    line(cx, cy - k / 2, cx, cy + k / 2, max(4, k / 4), C(60, 90, 200));
    line(cx, cy - k / 3, cx - k / 2, cy + k / 6, w2, C(60, 90, 200));
    line(cx, cy - k / 3, cx + k / 2, cy + k / 6, w2, C(60, 90, 200));
    line(cx, cy + k / 2, cx - k / 3, cy + k, w2, C(50, 50, 90));
    line(cx, cy + k / 2, cx + k / 3, cy + k, w2, C(50, 50, 90));
    fcircle(cx, hy, k / 3, C(240, 200, 170));
    fcircle(cx - k / 9, hy, max(2, k / 14), C(60, 40, 20));
    fcircle(cx + k / 9, hy, max(2, k / 14), C(60, 40, 20));
    if (mask) {
        frect(cx - k / 4, hy - k / 8, k / 2, k / 4, C(60, 160, 220));
        frect(cx - k / 2 - k / 6, cy - k / 3, k / 4, k / 2, C(120, 140, 160));
    }
}
static void iconAxe(int x, int y, int k) {
    line(x - k, y + k, x + k / 2, y - k, max(3, k / 4), C(150, 110, 60));
    fpoly({V(x + k / 2 - 2, y - k), V(x + k + k / 2, y - k + k / 3), V(x + k, y - k / 3), V(x + k / 4, y - k / 2)}, C(170, 180, 195));
}
static void iconCross(int x, int y, int k) {
    frect(x - k / 4, y - k, k / 2, 2 * k, C(210, 40, 40));
    frect(x - k, y - k / 4, 2 * k, k / 2, C(210, 40, 40));
}
static void iconGun(int x, int y, int k) {
    frect(x - k, y - k / 2, 2 * k, k / 2, C(70, 70, 80));
    frect(x - k / 2, y, k / 2, k, C(70, 70, 80));
}
static void iconCheck(int x, int y, int k) {
    polyline({V(x - k, y), V(x - k / 3, y + k * 2 / 3), V(x + k, y - k * 2 / 3)}, max(3, k / 3), C(40, 170, 70));
}
static void iconStone(int x, int y, int r) {
    fcircle(x, y, r, C(130, 130, 138));
    ocircle(x, y, r, 2, C(90, 90, 98));
}
static void sketchArrow(int x1, int y1, int x2, int y2, Col col) {
    line(x1, y1, x2, y2, 4, col);
    V d = vnorm(V(x2 - x1, y2 - y1));
    if (vlen(d) > 0) {
        V nrm(-d.y, d.x), tip(x2, y2);
        V pa = tip - d * 14 + nrm * 8, pb = tip - d * 14 - nrm * 8;
        fpoly({tip, pa, pb}, col);
    }
}
static void waveLine(int x, int y, int w) {
    polyline({V(x, y), V(x + w / 4, y - 6), V(x + w / 2, y), V(x + 3 * w / 4, y - 6), V(x + w, y)}, 3, C(60, 120, 200));
}
static void drawLoreNote() {  // записка с лором: текст на бумаге
    int px = (int)(W * 0.05f), py = (int)(H * 0.05f), pw = W - 2 * px, ph = (int)(H * 0.9f);
    frect(px, py, pw, ph, C(236, 226, 196));
    orect(px, py, pw, ph, C(120, 90, 60), 5);
    textC(fbig, T("lore_title"), C(90, 55, 35), W / 2.0f, py + fbig.h * 0.8f);
    Font* f = &fnorm;
    vector<string> lines = wrapText(*f, T("lore_note"), pw - 50);
    if ((int)lines.size() * (f->h + 4) > ph - fbig.h * 2 - 30) {
        f = &fsmall;
        lines = wrapText(*f, T("lore_note"), pw - 50);
    }
    int ty = py + fbig.h * 2;
    for (auto& ln : lines) {
        text(*f, ln, px + 25, ty, C(50, 40, 35));
        ty += f->h + 4;
    }
}
// рисунки Тимми: озёра, горы, хижины, упавший самолёт и алтарь
static void drawKidPic(int kind, int px, int py, int pw, int ph) {
    auto X = [&](float u) { return px + (int)(pw * u); };
    auto Y = [&](float v) { return py + (int)(ph * v); };
    Col ink = C(50, 40, 35);
    int sxn = X(0.88f), syn = Y(0.14f), sr = pw / 18;
    fcircle(sxn, syn, sr, C(250, 215, 70));
    for (int i = 0; i < 8; i++) {
        V d = vrot(V(1, 0), i * 45.0f);
        line(sxn + d.x * sr * 1.3f, syn + d.y * sr * 1.3f, sxn + d.x * sr * 1.9f, syn + d.y * sr * 1.9f, 3, C(250, 215, 70));
    }
    auto blob = [&](int x, int y, int w, int h, Col c) {
        fellipse(x - 3, y - 3, w + 6, h + 6, ink);
        fellipse(x, y, w, h, c);
    };
    auto native = [&](float u, float v) {
        int hx = X(u), hy = Y(v), r = max(4, pw / 40);
        fcircle(hx, hy, r, C(150, 100, 60));
        line(hx, hy + r, hx, hy + r * 4, 3, ink);
        line(hx - r * 2, hy + r * 2, hx + r * 2, hy + r * 2, 3, ink);
        line(hx, hy + r * 4, hx - r, hy + r * 6, 3, ink);
        line(hx, hy + r * 4, hx + r, hy + r * 6, 3, ink);
        line(hx + r * 3, hy - r * 2, hx + r * 3, hy + r * 6, 3, C(120, 80, 40));
    };
    if (kind == NT_DRAW_LAKE) {
        blob(X(0.08f), Y(0.30f), (int)(pw * 0.40f), (int)(ph * 0.26f), C(90, 160, 230));
        blob(X(0.52f), Y(0.44f), (int)(pw * 0.36f), (int)(ph * 0.22f), C(90, 160, 230));
        waveLine(X(0.14f), Y(0.43f), pw / 8);
        waveLine(X(0.58f), Y(0.55f), pw / 8);
        for (int i = 0; i < 5; i++) line(X(0.08f + i * 0.09f), Y(0.66f), X(0.10f + i * 0.09f), Y(0.60f), 3, C(60, 150, 70));
    } else if (kind == NT_DRAW_MOUNT) {
        fpoly({V((float)X(0.04f), (float)Y(0.64f)), V((float)X(0.28f), (float)Y(0.24f)), V((float)X(0.54f), (float)Y(0.64f))}, C(140, 130, 120));
        fpoly({V((float)X(0.34f), (float)Y(0.64f)), V((float)X(0.62f), (float)Y(0.12f)), V((float)X(0.94f), (float)Y(0.64f))}, C(120, 112, 105));
        fpoly({V((float)X(0.62f), (float)Y(0.12f)), V((float)X(0.54f), (float)Y(0.28f)), V((float)X(0.62f), (float)Y(0.25f)), V((float)X(0.70f), (float)Y(0.28f))}, C(245, 248, 255));
        fpoly({V((float)X(0.28f), (float)Y(0.24f)), V((float)X(0.23f), (float)Y(0.33f)), V((float)X(0.28f), (float)Y(0.31f)), V((float)X(0.33f), (float)Y(0.33f))}, C(245, 248, 255));
        polyline({V((float)X(0.04f), (float)Y(0.64f)), V((float)X(0.28f), (float)Y(0.24f)), V((float)X(0.54f), (float)Y(0.64f))}, 4, ink);
        polyline({V((float)X(0.34f), (float)Y(0.64f)), V((float)X(0.62f), (float)Y(0.12f)), V((float)X(0.94f), (float)Y(0.64f))}, 4, ink);
        fellipse(X(0.20f), Y(0.54f), (int)(pw * 0.10f), (int)(ph * 0.10f), C(20, 16, 26));
    } else if (kind == NT_DRAW_HUT) {
        for (int h = 0; h < 2; h++) {
            float u = h == 0 ? 0.08f : 0.52f, w = h == 0 ? 0.26f : 0.22f;
            frect(X(u), Y(0.40f), (int)(pw * w), (int)(ph * 0.24f), C(190, 150, 95));
            orect(X(u), Y(0.40f), (int)(pw * w), (int)(ph * 0.24f), ink, 3);
            fpoly({V((float)X(u - 0.03f), (float)Y(0.40f)), V((float)X(u + w / 2), (float)Y(0.20f)), V((float)X(u + w + 0.03f), (float)Y(0.40f))}, C(205, 175, 70));
            frect(X(u + w / 2 - 0.03f), Y(0.50f), (int)(pw * 0.06f), (int)(ph * 0.14f), C(70, 45, 30));
        }
        native(0.42f, 0.50f);
        native(0.84f, 0.50f);
    } else if (kind == NT_DRAW_PLANE) {
        polyline({V((float)X(0.02f), (float)Y(0.66f)), V((float)X(0.96f), (float)Y(0.66f))}, 3, C(60, 150, 70));
        fpoly({V((float)X(0.18f), (float)Y(0.46f)), V((float)X(0.68f), (float)Y(0.36f)), V((float)X(0.80f), (float)Y(0.42f)), V((float)X(0.72f), (float)Y(0.53f)), V((float)X(0.24f), (float)Y(0.56f))}, C(232, 232, 238));
        fpoly({V((float)X(0.38f), (float)Y(0.46f)), V((float)X(0.30f), (float)Y(0.62f)), V((float)X(0.46f), (float)Y(0.62f)), V((float)X(0.58f), (float)Y(0.44f))}, C(180, 190, 205));
        fpoly({V((float)X(0.18f), (float)Y(0.46f)), V((float)X(0.10f), (float)Y(0.30f)), V((float)X(0.26f), (float)Y(0.44f))}, C(190, 200, 215));
        polyline({V((float)X(0.12f), (float)Y(0.30f)), V((float)X(0.10f), (float)Y(0.20f)), V((float)X(0.15f), (float)Y(0.14f)), V((float)X(0.11f), (float)Y(0.06f))}, 4, C(70, 70, 75));
        fcircle(X(0.78f), Y(0.50f), pw / 24, C(240, 90, 40));
        fcircle(X(0.80f), Y(0.46f), pw / 40, C(255, 210, 70));
        for (int i = 0; i < 3; i++) fpoly({V((float)X(0.86f + i * 0.04f), (float)Y(0.66f)), V((float)X(0.89f + i * 0.04f), (float)Y(0.52f)), V((float)X(0.92f + i * 0.04f), (float)Y(0.66f))}, C(40, 130, 60));
    } else {  // NT_DRAW_ALTAR
        for (int i = 0; i < 6; i++) fcircle(X(0.1f + i * 0.16f), Y(0.08f + (i % 2) * 0.06f), max(2, pw / 90), C(250, 230, 120));
        fcircle(X(0.5f), Y(0.26f), pw / 9, C(255, 240, 150, 120));
        fpoly({V((float)X(0.28f), (float)Y(0.66f)), V((float)X(0.72f), (float)Y(0.66f)), V((float)X(0.66f), (float)Y(0.46f)), V((float)X(0.34f), (float)Y(0.46f))}, C(150, 150, 160));
        frect(X(0.30f), Y(0.42f), (int)(pw * 0.40f), (int)(ph * 0.05f), C(185, 185, 195));
        orect(X(0.30f), Y(0.42f), (int)(pw * 0.40f), (int)(ph * 0.05f), ink, 3);
        for (int c = 0; c < 2; c++) {
            float u = c == 0 ? 0.16f : 0.80f;
            frect(X(u), Y(0.46f), pw / 24, (int)(ph * 0.16f), C(240, 235, 220));
            fpoly({V((float)X(u + 0.005f), (float)Y(0.46f)), V((float)X(u + 0.02f), (float)Y(0.38f)), V((float)X(u + 0.036f), (float)Y(0.46f))}, C(255, 160, 40));
        }
        fcircle(X(0.44f), Y(0.385f), pw / 50, C(245, 205, 165));
        line(X(0.46f), Y(0.385f), X(0.60f), Y(0.385f), 5, C(60, 90, 200));
        fcircle(X(0.5f), Y(0.20f), pw / 40, C(230, 60, 80));
    }
    drawKid(X(0.5f), Y(0.84f), pw / 12);
}
static void drawCatNote() {  // пасхалка от разработчика
    int pw = (int)min(W * 0.8f, H * 0.55f), ph = (int)(pw * 0.8f), px = (W - pw) / 2, py = (int)(H * 0.08f);
    frect(px, py, pw, ph, C(255, 243, 220));
    orect(px, py, pw, ph, C(200, 120, 150), 5);
    auto X = [&](float u) { return px + (int)(pw * u); };
    auto Y = [&](float v) { return py + (int)(ph * v); };
    Col fur = C(245, 165, 60), fur2 = C(255, 205, 130), pink = C(255, 150, 170), ink = C(50, 40, 35);
    int cx = X(0.5f), cy = Y(0.50f), r = (int)(pw * 0.24f);
    drawCatBody(cx, cy, r, fur, fur2, pink, ink);
    fpoly({V(cx - r * 0.95f, cy - r * 0.2f), V(cx - r * 0.75f, cy - r * 1.45f), V(cx - r * 0.1f, cy - r * 0.85f)}, fur);
    fpoly({V(cx + r * 0.95f, cy - r * 0.2f), V(cx + r * 0.75f, cy - r * 1.45f), V(cx + r * 0.1f, cy - r * 0.85f)}, fur);
    fpoly({V(cx - r * 0.78f, cy - r * 0.45f), V(cx - r * 0.7f, cy - r * 1.1f), V(cx - r * 0.3f, cy - r * 0.8f)}, pink);
    fpoly({V(cx + r * 0.78f, cy - r * 0.45f), V(cx + r * 0.7f, cy - r * 1.1f), V(cx + r * 0.3f, cy - r * 0.8f)}, pink);
    fcircle(cx, cy, r, fur);
    ocircle(cx, cy, r, max(2, r / 22), C(214, 128, 40));
    for (int e = -1; e <= 1; e += 2) {  // пушистые щёки и румянец
        fpoly({V(cx + e * r * 0.98f, cy + r * 0.1f), V(cx + e * r * 1.14f, cy + r * 0.32f), V(cx + e * r * 0.92f, cy + r * 0.36f)}, fur);
        fpoly({V(cx + e * r * 0.92f, cy + r * 0.4f), V(cx + e * r * 1.08f, cy + r * 0.6f), V(cx + e * r * 0.84f, cy + r * 0.6f)}, fur);
        fcircle((int)(cx + e * r * 0.62f), (int)(cy + r * 0.32f), max(3, r / 7), C(255, 150, 170, 110));
    }
    fellipse((int)(cx - r * 0.65f), (int)(cy + r * 0.05f), (int)(r * 1.3f), (int)(r * 0.85f), fur2);
    for (int i = -1; i <= 1; i++) line(cx + i * r * 0.22f, cy - r * 0.95f, cx + i * r * 0.22f, cy - r * 0.55f, 4, C(200, 110, 30));
    for (int e = -1; e <= 1; e += 2) {
        fellipse((int)(cx + e * r * 0.45f - r * 0.15f), (int)(cy - r * 0.35f), (int)(r * 0.3f), (int)(r * 0.42f), ink);
        fcircle((int)(cx + e * r * 0.45f - r * 0.03f), (int)(cy - r * 0.25f), max(2, r / 14), C(255, 255, 255));
        fcircle((int)(cx + e * r * 0.45f + r * 0.04f), (int)(cy - r * 0.12f), max(1, r / 28), C(255, 255, 255, 190));
        for (int w = 0; w < 3; w++) line(cx + e * r * 0.55f, cy + r * 0.35f + w * r * 0.1f, cx + e * r * 1.25f, cy + r * 0.2f + w * r * 0.2f, 2, ink);
    }
    fpoly({V((float)cx - r * 0.12f, cy + r * 0.12f), V((float)cx + r * 0.12f, cy + r * 0.12f), V((float)cx, cy + r * 0.28f)}, pink);
    polyline({V(cx - r * 0.3f, cy + r * 0.42f), V((float)cx, cy + r * 0.32f), V(cx + r * 0.3f, cy + r * 0.42f)}, 3, ink);
    drawCatCollar(cx, cy, r);
    for (int hh = 0; hh < 2; hh++) {
        int hx = X(hh == 0 ? 0.14f : 0.84f), hy = Y(hh == 0 ? 0.22f : 0.72f), hr = max(5, pw / 40);
        fcircle(hx - hr, hy, hr, pink);
        fcircle(hx + hr, hy, hr, pink);
        fpoly({V((float)hx - hr * 2, (float)hy + 2), V((float)hx + hr * 2, (float)hy + 2), V((float)hx, (float)hy + hr * 3)}, pink);
    }
    int ty = py + ph + 14;
    for (auto& ln : wrapText(fnorm, T("cat_text"), (int)(W * 0.9f))) {
        textC(fnorm, ln, C(255, 235, 200), W / 2.0f, (float)ty);
        ty += fnorm.h + 4;
    }
    textC(fnorm, T("tap_close"), C(200, 200, 200), W / 2.0f, (float)(ty + 8));
}
static void drawNote(int kind) {
    if (kind == NT_LORE) {
        drawLoreNote();
        return;
    }
    if (kind == NT_CAT) {
        drawCatNote();
        return;
    }
    int pw = (int)min(W * 0.8f, H * 0.55f), ph = (int)(pw * 0.8f), px = (W - pw) / 2, py = (int)(H * 0.08f);
    frect(px, py, pw, ph, C(236, 226, 196));
    orect(px, py, pw, ph, C(120, 90, 60), 5);
    auto X = [&](float u) { return px + (int)(pw * u); };
    auto Y = [&](float v) { return py + (int)(ph * v); };
    Col ink = C(50, 40, 35);
    int k = max(10, pw / 20);
    if (kind == NT_CLIMB || kind == NT_SCUBA) {
        line(X(0.5f), Y(0.76f), X(0.5f), Y(0.45f), 5, ink);
        line(X(0.5f), Y(0.45f), X(0.22f), Y(0.18f), 5, ink);
        line(X(0.5f), Y(0.45f), X(0.78f), Y(0.18f), 5, ink);
        if (kind == NT_CLIMB) {
            polyline({V(X(0.40f), Y(0.64f)), V(X(0.45f), Y(0.58f)), V(X(0.50f), Y(0.65f)), V(X(0.55f), Y(0.58f)), V(X(0.60f), Y(0.64f))}, 5, C(120, 70, 40));
            iconAxe(X(0.16f), Y(0.16f), k);
            iconCheck(X(0.30f), Y(0.06f), k / 2);
            iconCross(X(0.84f), Y(0.16f), k);
            drawKid(X(0.5f), Y(0.84f), pw / 12);
        } else {
            waveLine(X(0.28f), Y(0.36f), pw / 10);
            waveLine(X(0.62f), Y(0.36f), pw / 10);
            waveLine(X(0.42f), Y(0.55f), pw / 10);
            iconCross(X(0.16f), Y(0.16f), k);
            iconGun(X(0.84f), Y(0.16f), k);
            iconCheck(X(0.70f), Y(0.06f), k / 2);
            drawKid(X(0.5f), Y(0.84f), pw / 12, true);
        }
    } else if (kind >= NT_DRAW_LAKE) {
        drawKidPic(kind, px, py, pw, ph);
    } else {
        for (int i = 0; i < 3; i++) iconStone(X(0.10f + 0.10f * i), Y(0.25f), k);
        textC(fnorm, "x3", ink, X(0.20f), Y(0.42f));
        sketchArrow(X(0.40f), Y(0.25f), X(0.50f), Y(0.25f), ink);
        frect(X(0.52f), Y(0.30f), pw / 9, ph / 12, C(90, 90, 100));
        line(X(0.56f), Y(0.30f), X(0.62f), Y(0.14f), 6, ink);
        fcircle(X(0.62f), Y(0.14f), max(5, k / 2), C(200, 40, 40));
        sketchArrow(X(0.68f), Y(0.25f), X(0.77f), Y(0.25f), ink);
        int gx = X(0.80f), gy = Y(0.10f), gw = (int)(pw * 0.16f), gh = (int)(ph * 0.34f);
        orect(gx, gy, gw, gh, ink, 4);
        for (int i = 1; i < 4; i++) line(gx + gw * i / 4, gy, gx + gw * i / 4, gy + gh, 3, ink);
        drawKid(X(0.5f), Y(0.80f), pw / 12);
        iconStone(X(0.5f) + pw / 18, Y(0.80f) - pw / 40, max(5, k / 2));
    }
    textC(fnorm, T("note"), ink, W / 2.0f, py + ph + fnorm.h);
    textC(fnorm, T("tap_close"), C(200, 200, 200), W / 2.0f, py + ph + 2 * fnorm.h + 6);
}

// мешок с вещами на месте гибели (сложная сложность); за экраном показываем стрелку-метку
static void drawBags(V cam) {
    for (auto& b : g.bags) {
        if (b.mode != g.mode) continue;
        int bx = sx(b.p, cam), by = sy(b.p, cam);
        if (bx > 40 && bx < W - 40 && by > 40 && by < H - 40) {
            float pu = 0.5f + 0.5f * sinf(g.t * 4);
            fcircle(bx, by, (int)(34 + 6 * pu), C(255, 220, 120, 70));
            drawBagD(bx, by);
        } else {
            V d = vnorm(b.p - g.p);
            float k = min(fabsf(d.x) > 0.001f ? (W / 2.0f - 60) / fabsf(d.x) : 1e9f, fabsf(d.y) > 0.001f ? (H / 2.0f - 60) / fabsf(d.y) : 1e9f);
            float ex = W / 2.0f + d.x * k, ey = H / 2.0f + d.y * k;
            fcircle((int)ex, (int)ey, 22, C(255, 220, 120, 120));
            fellipse((int)ex - 12, (int)ey - 8, 24, 20, C(120, 80, 40));
            line(ex, ey, ex + d.x * 38, ey + d.y * 38, 4, C(255, 220, 120));
        }
    }
}

// значок оружия (для инвентаря и предметов в мире); s — половина размера
static void drawWeaponIcon(int w, int cx, int cy, int s) {
    float f = (float)s, x = (float)cx, y = (float)cy;
    int th = max(2, s / 6);
    switch (w) {
        case W_FISTS:
            fcircle(cx, cy, (int)(f * 0.55f), C(240, 215, 180));
            for (int i = -1; i <= 1; i++) fcircle(cx + (int)(i * f * 0.3f), cy - (int)(f * 0.35f), max(2, s / 6), C(210, 180, 145));
            break;
        case W_OLDAXE:
        case W_AXE: {
            Col hd = w == W_AXE ? C(150, 190, 235) : C(160, 160, 165);
            line(x - f * 0.6f, y + f * 0.8f, x + f * 0.3f, y - f * 0.7f, th, C(130, 85, 40));
            fpoly({V(x + f * 0.15f, y - f * 0.8f), V(x + f * 0.85f, y - f * 0.5f), V(x + f * 0.75f, y + f * 0.1f), V(x + f * 0.3f, y - f * 0.25f)}, hd);
            break;
        }
        case W_BOW: {
            V prev(x - f * 0.2f, y - f * 0.85f);
            for (int i = 1; i <= 8; i++) {
                float a = -1.3f + 2.6f * i / 8;
                V q(x - f * 0.5f + f * 0.9f * cosf(a), y + f * 0.85f * sinf(a));
                line(prev.x, prev.y, q.x, q.y, th, C(150, 100, 50));
                prev = q;
            }
            line(x - f * 0.2f, y - f * 0.85f, x - f * 0.2f, y + f * 0.85f, 1, C(230, 230, 230));
            break;
        }
        case W_PISTOL:
        case W_FLARE: {
            Col bc = w == W_FLARE ? C(230, 120, 40) : C(70, 75, 85);
            frect(cx - (int)(f * 0.8f), cy - (int)(f * 0.35f), (int)(f * 1.5f), (int)(f * 0.5f), bc);
            frect(cx - (int)(f * 0.5f), cy, (int)(f * 0.4f), (int)(f * 0.7f), C(60, 40, 30));
            if (w == W_FLARE) fcircle(cx + (int)(f * 0.75f), cy - (int)(f * 0.1f), max(3, s / 4), C(255, 90, 50));
            break;
        }
        case W_SLING:
            line(x, y + f * 0.8f, x, y, th + 1, C(140, 95, 50));
            line(x, y, x - f * 0.6f, y - f * 0.7f, th + 1, C(140, 95, 50));
            line(x, y, x + f * 0.6f, y - f * 0.7f, th + 1, C(140, 95, 50));
            line(x - f * 0.6f, y - f * 0.7f, x + f * 0.6f, y - f * 0.7f, 2, C(200, 60, 60));
            break;
        case W_KATANA:
            line(x - f * 0.45f, y + f * 0.45f, x + f * 0.85f, y - f * 0.85f, th, C(225, 232, 245));
            line(x - f * 0.85f, y + f * 0.85f, x - f * 0.4f, y + f * 0.4f, th + 2, C(50, 40, 45));
            line(x - f * 0.55f, y + f * 0.25f, x - f * 0.25f, y + f * 0.55f, th, C(220, 180, 60));
            break;
        case W_MACHETE:
            fpoly({V(x - f * 0.35f, y + f * 0.45f), V(x + f * 0.75f, y - f * 0.9f), V(x + f * 0.95f, y - f * 0.7f), V(x - f * 0.05f, y + f * 0.65f)}, C(200, 210, 222));
            line(x - f * 0.85f, y + f * 0.85f, x - f * 0.3f, y + f * 0.3f, th + 2, C(80, 55, 30));
            break;
        case W_XBOW:
            frect(cx - (int)(f * 0.85f), cy - (int)(f * 0.12f), (int)(f * 1.7f), max(3, (int)(f * 0.24f)), C(130, 90, 50));
            line(x + f * 0.45f, y - f * 0.85f, x + f * 0.75f, y, th, C(150, 150, 158));
            line(x + f * 0.75f, y, x + f * 0.45f, y + f * 0.85f, th, C(150, 150, 158));
            line(x + f * 0.45f, y - f * 0.85f, x + f * 0.45f, y + f * 0.85f, 1, C(235, 235, 235));
            break;
        case W_SPEAR:
            line(x - f * 0.9f, y + f * 0.9f, x + f * 0.55f, y - f * 0.55f, th + 1, C(130, 92, 56));
            fpoly({V(x + f * 0.53f, y - f * 0.37f), V(x + f * 1.0f, y - f * 1.0f), V(x + f * 0.37f, y - f * 0.53f)}, C(200, 208, 218));
            break;
        case W_SPRAY:
            frect(cx - (int)(f * 0.3f), cy - (int)(f * 0.45f), (int)(f * 0.6f), (int)(f * 1.0f), C(235, 140, 190));
            frect(cx - (int)(f * 0.2f), cy - (int)(f * 0.7f), (int)(f * 0.4f), (int)(f * 0.25f), C(150, 155, 165));
            fcircle(cx + (int)(f * 0.45f), cy - (int)(f * 0.6f), max(3, s / 4), C(255, 150, 40));
            break;
        default:  // бензопила
            frect(cx - (int)(f * 0.8f), cy - (int)(f * 0.3f), (int)(f * 0.9f), (int)(f * 0.7f), C(235, 130, 30));
            frect(cx + (int)(f * 0.1f), cy - (int)(f * 0.15f), (int)(f * 0.85f), (int)(f * 0.3f), C(170, 175, 185));
            for (int i = 0; i < 5; i++) frect(cx + (int)(f * (0.15f + i * 0.17f)), cy + (int)(f * 0.15f), max(2, s / 8), max(2, s / 6), C(60, 60, 66));
            break;
    }
}
// оружие, лежащее в мире (катана, сигнальный пистолет)
static void drawWorldPickups(V cam) {
    if (g.mode != -1) return;
    for (auto& nt : g.owNotes) {  // особый рисунок с котиком
        int ax = sx(nt.p, cam), ay = sy(nt.p, cam);
        if (ax < -60 || ax > W + 60 || ay < -60 || ay > H + 60) continue;
        float pu = 0.5f + 0.5f * sinf(g.t * 3);
        fcircle(ax, ay, (int)(34 + 6 * pu), C(255, 170, 210, 70));
        frect(ax - 18, ay - 14, 36, 28, C(255, 243, 220));
        orect(ax - 18, ay - 14, 36, 28, C(200, 120, 150), 2);
        fpoly({V((float)ax - 9, (float)ay - 4), V((float)ax - 8, (float)ay - 12), V((float)ax - 3, (float)ay - 6)}, C(245, 165, 60));
        fpoly({V((float)ax + 9, (float)ay - 4), V((float)ax + 8, (float)ay - 12), V((float)ax + 3, (float)ay - 6)}, C(245, 165, 60));
        fcircle(ax, ay + 1, 9, C(245, 165, 60));
        fcircle(ax - 3, ay, 1, C(50, 40, 35));
        fcircle(ax + 3, ay, 1, C(50, 40, 35));
        fcircle(ax, ay + 4, 1, C(255, 150, 170));
        fpoly({V((float)ax + 18, (float)ay + 14), V((float)ax + 8, (float)ay + 14), V((float)ax + 18, (float)ay + 4)}, C(222, 196, 170));  // загнутый уголок
        fcircle(ax + 12, ay - 8, 2, C(255, 150, 170));
    }
    for (auto& wp : g.wpicks) {
        if (wp.got) continue;
        int ax = sx(wp.p, cam), ay = sy(wp.p, cam);
        if (ax < -60 || ax > W + 60 || ay < -60 || ay > H + 60) continue;
        float pu = 0.5f + 0.5f * sinf(g.t * 4);
        fcircle(ax, ay, (int)(34 + 6 * pu), C(255, 230, 140, 60));
        fcircle(ax, ay, 24, C(30, 34, 44, 200));
        ocircle(ax, ay, 24, 2, C(255, 230, 140));
        drawWeaponIcon(wp.kind == WP_KATANA ? W_KATANA : W_FLARE, ax, ay, 14);
    }
}
static void drawBlasts(V cam) {
    for (auto& b : g.blasts) {
        float k = 1 - b.t / 0.45f;
        int ax = sx(b.p, cam), ay = sy(b.p, cam);
        fcircle(ax, ay, (int)(30 + 90 * k), C(255, 140, 30, (int)(200 * (1 - k))));
        fcircle(ax, ay, (int)(18 + 50 * k), C(255, 230, 120, (int)(230 * (1 - k))));
    }
}
static void drawDoor(const Door& d, Cave& cv, int ox, int oy) {
    int x = ox + d.r.x, y = oy + d.r.y, w = d.r.w, h = d.r.h;
    Col col = d.gold ? C(212, 172, 48) : C(170, 175, 190);
    if (doorFlag(cv, d.name)) {
        frect(x, y, w, h, C(50, 55, 62));
        orect(x, y, w, h, col, 3);
        return;
    }
    frect(x, y, w, h, C(62, 72, 90));
    orect(x, y, w, h, col, 4);
    int cx = x + w / 2, cy = y + h / 2;
    line(cx, y, cx, y + h, 4, C(40, 46, 60));
    frect(cx - 12, cy - 9, 24, 18, C(25, 28, 36));
    frect(cx - 8, cy - 5, 16, 10, col);
    fcircle(cx, cy - 16, 4, C(220, 50, 40));
}
static void drawCorpse(int x, int y, int ang, int kind) {
    V d = vrot(V(1, 0), (float)ang), n(-d.y, d.x);
    Col coat = kind == 0 ? C(232, 232, 238) : C(95, 105, 70);
    auto ln = [&](V a, V b, int w, Col c) { line(x + a.x, y + a.y, x + b.x, y + b.y, w, c); };
    ln(d * -10.0f, d * -34.0f + n * 7.0f, 7, C(60, 60, 75));
    ln(d * -10.0f, d * -34.0f - n * 7.0f, 7, C(60, 60, 75));
    ln(d * -12.0f, d * 12.0f, 16, coat);
    ln(n * 2.0f, d * 8.0f - n * 2.0f, 5, C(150, 25, 28));
    ln(d * 8.0f + n * 6.0f, d * 22.0f + n * 18.0f, 5, coat);
    ln(d * 8.0f - n * 6.0f, d * 22.0f - n * 18.0f, 5, coat);
    V h = d * 20.0f;
    fcircle((int)(x + h.x), (int)(y + h.y), 9, C(226, 190, 160));
}
static void drawGirl(int x, int y) {
    line(x - 14, y, x + 8, y, 12, C(200, 120, 160));
    line(x - 14, y, x - 28, y + 5, 5, C(200, 120, 160));
    line(x - 14, y, x - 28, y - 5, 5, C(200, 120, 160));
    fcircle(x + 18, y, 8, C(240, 200, 170));
    line(x + 14, y - 7, x + 26, y - 3, 3, C(90, 60, 40));
}
static void drawLab(Cave& cv, int ox, int oy) {
    Decor& dc = cv.decor;
    for (auto& r : GEO[5].floor) {
        for (int gx = r.x - r.x % 100 + 100; gx < r.x + r.w; gx += 100) line(ox + gx, oy + r.y, ox + gx, oy + r.y + r.h, 1, C(180, 186, 198));
        for (int gy = r.y - r.y % 100 + 100; gy < r.y + r.h; gy += 100) line(ox + r.x, oy + gy, ox + r.x + r.w, oy + gy, 1, C(180, 186, 198));
    }
    auto vis = [&](int x, int y) { return ox + x > -100 && ox + x < W + 100 && oy + y > -100 && oy + y < H + 100; };
    for (auto& b : dc.blood)
        if (vis(b[0], b[1])) {
            fcircle(ox + b[0], oy + b[1], b[2], C(105, 16, 20));
            fcircle(ox + b[0] + b[2] / 3, oy + b[1] - b[2] / 4, max(3, b[2] / 2), C(130, 24, 28));
        }
    for (auto& c : dc.corpses)
        if (c.trail >= 0 && vis((int)c.p.x, (int)c.p.y))
            for (int i = 1; i < 7; i++) {
                V tq = c.p + vrot(V(i * 14.0f, 0), (float)c.trail);
                fcircle((int)(ox + tq.x), (int)(oy + tq.y), 4, C(100, 15, 20));
            }
    for (auto& s : dc.scorch)
        if (vis(s[0], s[1])) {
            fcircle(ox + s[0], oy + s[1], s[2], C(28, 26, 28));
            ocircle(ox + s[0], oy + s[1], s[2] + 6, 3, C(70, 60, 55));
            for (int k = 0; k < 5; k++) {
                V dv = vrot(V(s[2] + 16.0f, 0), (float)(k * 72 + (s[0] + s[1]) % 60));
                line(ox + s[0], oy + s[1], ox + s[0] + dv.x, oy + s[1] + dv.y, 2, C(60, 55, 52));
            }
        }
    for (auto& gl : dc.glass)
        if (vis(gl[0], gl[1])) {
            vector<V> pts;
            for (V q : {V(9, 0), V(-4, 6), V(-4, -6)}) {
                V r = vrot(q, (float)gl[2]);
                pts.push_back(V(ox + gl[0] + r.x, oy + gl[1] + r.y));
            }
            fpoly(pts, C(190, 225, 238));
            opoly(pts, 1, C(120, 170, 190));
        }
    for (auto& p : dc.pebbles)
        if (vis(p[0], p[1])) {
            fcircle(ox + p[0], oy + p[1], p[2], C(130, 130, 136));
            ocircle(ox + p[0], oy + p[1], p[2], 1, C(95, 95, 102));
        }
    for (auto& c : dc.corpses)
        if (vis((int)c.p.x, (int)c.p.y)) drawCorpse((int)(ox + c.p.x), (int)(oy + c.p.y), c.ang, c.kind);
    if (!dc.cardGot) {
        int cx = (int)(ox + dc.cardP.x), cy = (int)(oy + dc.cardP.y);
        ocircle(cx, cy, 18, 2, C(255, 255, 150));
        frect(cx - 10, cy - 7, 20, 14, C(160, 185, 215));
        frect(cx - 10, cy - 2, 20, 4, C(60, 80, 120));
    }
    int ax = (int)(ox + ALTAR_P.x), ay = (int)(oy + ALTAR_P.y);
    frect(ax - 56, ay - 34, 112, 68, C(90, 85, 98));
    orect(ax - 56, ay - 34, 112, 68, C(130, 124, 140), 4);
    ocircle(ax, ay, 22 + (int)(g.t * 6) % 4, 3, C(200, 60, 60));
    for (int k = -1; k <= 1; k += 2) {
        frect(ax + k * 40 - 4, ay - 52, 8, 18, C(230, 225, 200));
        fcircle(ax + k * 40, ay - 58, 5 + (int)(g.t * 9) % 3, C(255, 190, 60));
    }
    int tx = (int)(ox + COT_P.x), ty = (int)(oy + COT_P.y);
    frect(tx - 38, ty - 62, 76, 124, C(150, 150, 160));
    orect(tx - 38, ty - 62, 76, 124, C(90, 100, 115), 4);
    frect(tx - 32, ty - 16, 64, 72, C(90, 110, 170));
    fcircle(tx, ty - 36, 14, C(240, 200, 170));
    fcircle(tx - 5, ty - 38, 2, C(60, 40, 20));
    fcircle(tx + 5, ty - 38, 2, C(60, 40, 20));
    textC(fnorm, T("timmy"), C(40, 40, 60), tx, ty - 82);
    if (cv.girl.exists && (cv.girl.state == 0 || cv.girl.state == 2)) drawGirl((int)(ox + cv.girl.p.x), (int)(oy + cv.girl.p.y));
}
static void drawTorch(int x, int y) {
    line(x, y + 30, x, y + 2, 5, C(90, 60, 35));
    fcircle(x, y - 8, 14, C(226, 220, 200));
    frect(x - 8, y + 2, 16, 8, C(226, 220, 200));
    fcircle(x - 5, y - 10, 4, C(30, 25, 25));
    fcircle(x + 5, y - 10, 4, C(30, 25, 25));
    fpoly({V(x, y - 5), V(x - 3, y), V(x + 3, y)}, C(40, 30, 30));
    for (int tx : {-4, 0, 4}) line(x + tx, y + 3, x + tx, y + 9, 1, C(90, 85, 80));
    int f = (int)(g.t * 10) % 3;
    fcircle(x, y - 26, 9 + f, C(255, 120, 20));
    fcircle(x, y - 28, 5 + f / 2, C(255, 210, 80));
}
// скальная стена обрыва: полосы пород, трещины, зацепы и крюки (без надписей)
static void drawCliffFace(float cx, float cy, float cw, float ch, int ox, int oy) {
    int x = (int)(ox + cx), y = (int)(oy + cy), w = (int)cw, h = (int)ch;
    frect(x, y, w, h, C(104, 76, 52));
    for (int i = 0; i < w; i += 26) frect(x + i, y, 13, h, ((i / 26) % 2) ? C(94, 68, 46) : C(114, 84, 58));  // вертикальные плиты
    for (int yy = 14; yy < h; yy += 22) line(x, y + yy + (yy * 7) % 5, x + w, y + yy - (yy * 3) % 5, 3, C(70, 50, 34));  // слои
    for (int k = 0; k < 5; k++) {  // трещины
        int tx = x + 16 + (k * 53 + (int)cx) % max(20, w - 32), ty = y + 10 + (k * 37) % max(20, h - 60);
        line(tx, ty, tx + 8, ty + 18, 2, C(48, 34, 24));
        line(tx + 8, ty + 18, tx - 2, ty + 34, 2, C(48, 34, 24));
    }
    for (int k = 0; k < 9; k++) {  // зацепы и крюки
        int hx = x + 14 + (k * 29 + (int)cy) % max(20, w - 28), hy = y + 12 + (k * 47) % max(20, h - 24);
        fcircle(hx, hy, 4, C(160, 130, 96));
        if (k % 3 == 0) line(hx - 5, hy, hx + 5, hy, 2, C(170, 175, 185));
    }
    frect(x, y, w, 8, C(150, 120, 90));        // верхний карниз
    frect(x, y + h - 8, w, 8, C(60, 44, 30));  // нижняя кромка
    frect(x, y, 6, h, C(70, 50, 34));
    frect(x + w - 6, y, 6, h, C(70, 50, 34));
}
static bool opVisible(const Carve& c, int ox, int oy, int pad) {
    float x0, y0, x1, y1;
    if (c.type == 0) { x0 = c.x - c.a; x1 = c.x + c.a; y0 = c.y - c.a; y1 = c.y + c.a; }
    else if (c.type == 1) { x0 = c.x; x1 = c.x + c.a; y0 = c.y; y1 = c.y + c.b; }
    else { x0 = c.x - c.a; x1 = c.x + c.a; y0 = c.y - c.b; y1 = c.y + c.b; }
    return x1 + ox + pad >= 0 && x0 + ox - pad <= W && y1 + oy + pad >= 0 && y0 + oy - pad <= H;
}
static void fillOp(const Carve& c, int ox, int oy, int grow, Col col) {
    if (c.type == 0) fcircle((int)(ox + c.x), (int)(oy + c.y), (int)(c.a + grow), col);
    else if (c.type == 1) frect((int)(ox + c.x) - grow, (int)(oy + c.y) - grow, (int)c.a + 2 * grow, (int)c.b + 2 * grow, col);
    else fellipse((int)(ox + c.x - c.a) - grow, (int)(oy + c.y - c.b) - grow, (int)(2 * c.a) + 2 * grow, (int)(2 * c.b) + 2 * grow, col);
}
static void drawGeo(int mode, int ox, int oy) {
    const Geo& geo = GEO[mode];
    Cave& cv = g.caves[mode];
    Col rockc = C(20, 16, 26), edgec = C(95, 85, 105);
    if (mode == 5) {
        rockc = C(34, 38, 46);
        edgec = C(120, 132, 148);
    } else if (mode == 7) {
        rockc = C(20, 18, 28);
        edgec = C(95, 90, 110);
    }
    frect(0, 0, W + 500, H + 500, rockc);
    for (auto& c : geo.ops)
        if (opVisible(c, ox, oy, 14)) fillOp(c, ox, oy, 10, edgec);  // каменная кромка вокруг всех проходов
    Col fl = FLOORC[mode];
    for (auto& c : geo.ops) {  // фигуры рисуются в порядке создания: поздние перекрывают ранние, как в сетке проходимости
        if (!opVisible(c, ox, oy, 4)) continue;
        if (c.z == Z_FLOOR) fillOp(c, ox, oy, 0, fl);
        else if (c.z == Z_WATER) {
            fillOp(c, ox, oy, 0, C(30, 90, 160));
            if (c.type == 0 && ((int)(c.x * 0.37f + c.y * 0.61f)) % 3 == 0) {  // блики на воде
                float sw = sinf(g.t * 1.6f + c.x * 0.05f) * 3;
                line(ox + c.x - c.a * 0.5f, oy + c.y + sw, ox + c.x + c.a * 0.4f, oy + c.y + sw, 2, C(90, 150, 220));
            } else if (c.type == 1)
                for (int yy = (int)c.y + 30; yy < c.y + c.b; yy += 60) line(ox + c.x + 20, oy + yy, ox + c.x + c.a - 20, oy + yy, 2, C(90, 150, 220));
        } else if (c.z == Z_CLIFF) drawCliffFace(c.x, c.y, c.a, c.b, ox, oy);
        else if (c.z == Z_GATE) {
            int rx = (int)(ox + c.x), ry = (int)(oy + c.y), rw = (int)c.a, rh = (int)c.b;
            if (cv.gate) {
                frect(rx, ry, rw, 6, C(60, 60, 70));
            } else {
                frect(rx, ry, rw, rh, C(60, 60, 72));
                for (int xx = rx + 8; xx < rx + rw; xx += 26) frect(xx, ry, 8, rh, C(170, 175, 185));
            }
        }
    }
    if (mode == 5) drawLab(cv, ox, oy);
    for (auto& d : geo.doors) drawDoor(d, cv, ox, oy);
    for (auto& d : cv.deco) drawCaveDecoAt(d.a, (int)(ox + d.p.x), (int)(oy + d.p.y), d.r);
    for (auto& it : cv.items) {
        if (it.got) continue;
        int x = (int)(ox + it.p.x), y = (int)(oy + it.p.y);
        ocircle(x, y, 26, 2, C(255, 230, 120));
        if (it.kind == IT_CLIMB) {
            iconAxe(x, y, 14);
        } else if (it.kind == IT_FLASH) {
            drawFlashlightIcon(x, y, 20);
        } else {
            frect(x - 8, y - 14, 16, 28, C(120, 140, 160));
            fcircle(x, y - 20, 9, C(60, 160, 220));
            line(x + 8, y - 8, x + 18, y + 6, 3, C(60, 60, 70));
        }
    }
    for (auto& nt : cv.notes) {
        int x = (int)(ox + nt.p.x), y = (int)(oy + nt.p.y);
        frect(x - 14, y - 10, 28, 20, C(236, 226, 196));
        orect(x - 14, y - 10, 28, 20, C(120, 90, 60), 2);
        line(x - 8, y - 3, x + 8, y - 3, 2, C(90, 70, 50));
        line(x - 8, y + 3, x + 4, y + 3, 2, C(90, 70, 50));
    }
    for (auto& st : cv.stones) iconStone((int)(ox + st.x), (int)(oy + st.y), 10);
    if (cv.hasLever) {
        int lx = (int)(ox + cv.lever.x), ly = (int)(oy + cv.lever.y);
        frect(lx - 34, ly - 10, 68, 22, C(90, 90, 100));
        for (int i = 0; i < 3; i++) {
            int sxp = lx - 22 + 22 * i;
            if (i < cv.slots) iconStone(sxp, ly + 1, 8);
            else fcircle(sxp, ly + 1, 8, C(40, 40, 48));
        }
        line(lx, ly - 10, lx + 18, ly - 40, 6, C(60, 60, 70));
        fcircle(lx + 18, ly - 40, 7, C(200, 40, 40));
        textC(fnorm, T("lever"), C(230, 230, 240), lx, ly + 34);
    }
    for (auto& tq : cv.torches) drawTorch((int)(ox + tq.x), (int)(oy + tq.y));
}

// =====================================================================
//  БАЗА В ГОРЕ: обзорная площадка внутри высокой скалы.
//  Спереди — окно в скале с панорамой острова далеко внизу (карта собирается из настоящей карты мира),
//  выше игрока на пьедестале парит главный артефакт: рядом с ним выбирается концовка.
// =====================================================================
static const int PAN_X = 150, PAN_Y = 24, PAN_W = 1300, PAN_H = 576;  // окно с панорамой (координаты комнаты)
static const int PAN_ISL = 560;                                         // сторона обзора острова в пикселях
static const float PAN_EXT = 5500.0f;                                   // сколько мировых единиц помещается в обзор
static float panScale() { return PAN_ISL / PAN_EXT; }
static V panPt(V q) {  // мировая точка -> точка комнаты
    float s = panScale();
    return V(PAN_X + PAN_W / 2.0f + (q.x - ISLE_C.x) * s, PAN_Y + PAN_H / 2.0f - 16 + (q.y - ISLE_C.y) * s);
}
struct PanLayer {
    Col c;
    vector<SDL_Rect> r;
};
static vector<PanLayer> g_pan;
static Col panColor(V q) {  // цвет клетки обзора: океан с глубиной, пляж, трава, снег, горы, озёра, воронка
    float e = coastE(q);
    float swell = 7 * sinf(q.x * 0.011f + q.y * 0.014f);
    if (e < 0) {
        for (int i = 0; i < N_ISLETS; i++) {  // декоративные островки вокруг
            float d = vdist(q, ISLETS[i].c);
            if (d > 400) continue;
            float rr = isletR(ISLETS[i], atan2f(q.y - ISLETS[i].c.y, q.x - ISLETS[i].c.x));
            if (d < rr * 0.74f) return C(62, 146, 64);
            if (d < rr) return C(226, 210, 148);
            if (d < rr * 1.3f) return C(128, 208, 214);
        }
        float dep = -e;
        if (dep < 70) return C(128, 210, 214);
        if (dep < 170) return natShade(C(74, 164, 210), (int)swell);
        if (dep < 330) return natShade(C(44, 124, 196), (int)swell);
        if (dep < 620) return natShade(C(30, 100, 178), (int)swell);
        return natShade(C(22, 80, 152), (int)swell);
    }
    if (vdist(q, CRATER_P) < CRATER_R) return C(58, 34, 28);
    if (vdist(q, CRATER_P) < CRATER_R + 40) return C(104, 82, 58);
    if (inLake(q, 0)) return iceAt(q) ? C(190, 220, 240) : C(66, 142, 216);
    if (e < 36) return C(206, 190, 128);
    if (e < BEACH) return C(232, 216, 156);
    for (auto& m : MOUNTAINS) {
        float d = vdist(q, m.c + V(0, 40 * m.k));
        if (d < 80 * m.k) return C(240, 245, 250);
        if (d < 170 * m.k) return C(118, 118, 132);
        if (d < 230 * m.k) return C(92, 96, 86);
    }
    if (q.y < SNOW_Y - 60) return natShade(C(236, 242, 248), (int)swell);
    if (q.y < SNOW_Y + 60) return C(168, 196, 172);
    float tone = 0.5f + 0.5f * sinf(q.x * 0.0042f) * sinf(q.y * 0.0051f + 1.0f);
    if (tone < 0.33f) return C(48, 128, 56);
    if (tone < 0.66f) return C(60, 142, 62);
    return C(76, 158, 72);
}
static void buildPanorama() {
    map<unsigned, vector<SDL_Rect>> m;
    const int CP = 5;
    int cols = PAN_W / CP, rows = PAN_H / CP;
    float s = panScale();
    for (int ry = 0; ry < rows; ry++) {
        unsigned runKey = 0xFFFFFFFEu;
        int runStart = -1;
        for (int cx = 0; cx <= cols; cx++) {
            unsigned key = 0xFFFFFFFFu;
            if (cx < cols) {
                V q = ISLE_C + V((cx * CP + CP / 2.0f - PAN_W / 2.0f) / s, (ry * CP + CP / 2.0f - PAN_H / 2.0f + 16) / s);
                Col c = panColor(q);
                key = ((unsigned)c.r << 16) | ((unsigned)c.g << 8) | (unsigned)c.b;
            }
            if (key != runKey) {
                if (runStart >= 0) {
                    SDL_Rect r = {runStart * CP, ry * CP, (cx - runStart) * CP, CP};
                    m[runKey].push_back(r);
                }
                runStart = cx;
                runKey = key;
            }
        }
    }
    g_pan.clear();
    for (auto& kv : m) {
        PanLayer pl;
        pl.c = C((int)((kv.first >> 16) & 255), (int)((kv.first >> 8) & 255), (int)(kv.first & 255));
        pl.r = kv.second;
        g_pan.push_back(pl);
    }
}
static void drawBaseArtifact(int cx, int cy) {  // главный артефакт: парящий кристалл в кольцах света
    float tm = g.t;
    int y = cy + (int)(sinf(tm * 1.6f) * 5);
    int pulse = (int)(6 * sinf(tm * 2.4f));
    blendMode(SDL_BLENDMODE_ADD);
    for (int k = 0; k < 3; k++)  // луч света вверх, в небо за окном
        fpoly({V(cx - 12.0f - k * 8, y + 20.0f), V(cx + 12.0f + k * 8, y + 20.0f), V(cx + 30.0f + k * 16, y - 440.0f), V(cx - 30.0f - k * 16, y - 440.0f)}, C(60, 150, 235, 9));
    fcircle(cx, y, 104, C(30, 110, 190, 10 + pulse / 2));
    fcircle(cx, y, 68, C(40, 140, 220, 16 + pulse));
    fcircle(cx, y, 40, C(90, 190, 255, 26 + pulse));
    blendMode(SDL_BLENDMODE_BLEND);
    auto ring = [&](float R, float tilt, float phase, Col col, bool front) {
        for (int i = 0; i < 32; i++) {
            float a0 = i * 6.2832f / 32 + phase, a1 = (i + 1) * 6.2832f / 32 + phase;
            if ((sinf((a0 + a1) * 0.5f) >= 0) != front) continue;
            line(cx + cosf(a0) * R, y + sinf(a0) * R * tilt, cx + cosf(a1) * R, y + sinf(a1) * R * tilt, 2, col);
        }
    };
    ring(52, 0.32f, tm * 0.9f, C(240, 200, 80, 190), false);
    ring(38, 0.55f, -tm * 1.3f, C(170, 210, 255, 190), false);
    float rx = sinf(tm * 0.7f) * 9;  // ребро кристалла «вращается»
    V T(cx, y - 38.0f), UL(cx - 19.0f, y - 14.0f), UR(cx + 19.0f, y - 14.0f), LL(cx - 19.0f, y + 12.0f), LR(cx + 19.0f, y + 12.0f), B(cx, y + 36.0f);
    V RT(cx + rx, y - 14.0f), RB(cx + rx, y + 12.0f);
    fpoly({T, UR, LR, B, LL, UL}, C(60, 170, 232));
    fpoly({T, UL, LL, B, RB, RT}, C(128, 224, 255));
    fpoly({T, RT, RB, B, LR, UR}, C(26, 108, 190));
    fpoly({T, UL, RT}, C(206, 246, 255));
    fpoly({T, RT, UR}, C(150, 222, 250));
    opoly({T, UR, LR, B, LL, UL}, 2, C(224, 250, 255, 210));
    line(cx - 12.0f, y - 12.0f, cx - 12.0f, y + 8.0f, 2, C(255, 255, 255, 170));
    fcircle(cx + (int)(rx * 0.5f), y, 7, C(255, 255, 255, 150 + pulse * 6));
    ring(52, 0.32f, tm * 0.9f, C(250, 214, 96, 230), true);
    ring(38, 0.55f, -tm * 1.3f, C(190, 224, 255, 230), true);
    for (int k = 0; k < 8; k++) {  // искорки вокруг
        float a = tm * 0.8f + k * 0.785f, rr = 64 + 10 * sinf(tm * 1.5f + k);
        int px = cx + (int)(cosf(a) * rr), py = y + (int)(sinf(a) * rr * 0.5f) - 10;
        int al = (int)clampf(120 + 130 * sinf(tm * 3 + k * 1.7f), 0.0f, 255.0f);
        line((float)(px - 3), (float)py, (float)(px + 3), (float)py, 1, C(210, 240, 255, al));
        line((float)px, (float)(py - 3), (float)px, (float)(py + 3), 1, C(210, 240, 255, al));
    }
}
static void drawBaseMountain(V cam) {
    int ox = (int)(-cam.x), oy = (int)(-cam.y);
    float tm = g.t;
    frect(0, 0, W + 500, H + 500, C(30, 28, 38));  // вокруг — тёмная скала
    for (int yy = ((oy % 70) + 70) % 70 - 70; yy < H + 70; yy += 70) {  // пласты породы
        int idx = (yy - oy) / 70;
        line(0.0f, yy + natF(idx, 1) * 12, (float)W + 400, yy + natF(idx, 2) * 12, 1, C(44, 40, 54));
        line(0.0f, yy + 2 + natF(idx, 1) * 12, (float)W + 400, yy + 2 + natF(idx, 2) * 12, 1, C(22, 20, 30));
    }
    // ----- окно в скале с панорамой -----
    int wx = ox + PAN_X, wy = oy + PAN_Y;
    if (g_pan.empty()) buildPanorama();
    frect(wx - 18, wy - 18, PAN_W + 36, PAN_H + 36, C(70, 66, 82));
    frect(wx - 9, wy - 9, PAN_W + 18, PAN_H + 18, C(44, 40, 54));
    SDL_Rect clipR = {wx, wy, PAN_W, PAN_H};
    SDL_RenderSetClipRect(ren, &clipR);
    frect(wx, wy, PAN_W, PAN_H, C(22, 80, 152));
    for (auto& L : g_pan) {
        for (auto& r : L.r) {
            SDL_Rect rr = {wx + r.x, wy + r.y, r.w, r.h};
            spans.push_back(rr);
        }
        flushSpans(L.c);
    }
    for (int pass = 0; pass < 2; pass++) {  // деревья: тёмные точки (в снегу светлее)
        for (auto& tr : g.trees) {
            if ((tr.y < SNOW_Y) != (pass == 1)) continue;
            V p = panPt(tr);
            SDL_Rect rr = {wx + (int)p.x - PAN_X - 1, wy + (int)p.y - PAN_Y - 1, 3, 3};
            spans.push_back(rr);
        }
        flushSpans(pass == 1 ? C(150, 190, 170) : C(24, 94, 42));
    }
    if (gfx >= 1) {  // облака: тени на острове и сами облака плывут медленно
        for (int k = 0; k < 7; k++) {
            float cxp = fmodf(tm * (4.0f + k * 1.3f) + k * 230, PAN_W + 400.0f) - 200, cyp = 50 + (k * 83) % 480;
            for (int j = 0; j < 5; j++) fellipse((int)(wx + cxp + j * 26 - 60 + 36), (int)(wy + cyp + (j % 2) * 6 + 70), 74 - j * 4, 30 - j * 2, C(0, 20, 40, 34));
        }
        for (int k = 0; k < 7; k++) {
            float cxp = fmodf(tm * (4.0f + k * 1.3f) + k * 230, PAN_W + 400.0f) - 200, cyp = 50 + (k * 83) % 480;
            for (int j = 0; j < 5; j++) fellipse((int)(wx + cxp + j * 26 - 60), (int)(wy + cyp + (j % 2) * 6), 74 - j * 4, 30 - j * 2, C(255, 255, 255, 120));
        }
    }
    V mk = panPt(BASE_DOOR_P);  // отметка базы: золотая пульсирующая точка
    int mx = wx + (int)mk.x - PAN_X, my = wy + (int)mk.y - PAN_Y;
    for (auto& v : VILLAGES) {  // посёлки
        V p = panPt(v);
        frect(wx + (int)p.x - PAN_X - 3, wy + (int)p.y - PAN_Y - 3, 7, 7, C(120, 80, 48));
        frect(wx + (int)p.x - PAN_X - 2, wy + (int)p.y - PAN_Y - 2, 5, 5, C(212, 156, 96));
    }
    V cv[5] = {CAVES_P[0], CAVES_P[1], CAVES_P[2], CAVE4_P, CRATER_CAVE_P};
    for (auto& c : cv) {  // входы в пещеры
        V p = panPt(c);
        fcircle(wx + (int)p.x - PAN_X, wy + (int)p.y - PAN_Y, 3, C(16, 12, 20));
        ocircle(wx + (int)p.x - PAN_X, wy + (int)p.y - PAN_Y, 4, 1, C(210, 210, 220));
    }
    for (V pl : {PLANE_P, PLANE2_P}) {  // обломки самолётов
        V p = panPt(pl);
        int px = wx + (int)p.x - PAN_X, py = wy + (int)p.y - PAN_Y;
        line((float)(px - 4), (float)py, (float)(px + 4), (float)py, 2, C(240, 240, 248));
        line((float)px, (float)(py - 3), (float)px, (float)(py + 3), 2, C(240, 240, 248));
    }
    V fp = panPt(FIRE_P);  // наш костёр
    blendMode(SDL_BLENDMODE_ADD);
    fcircle(wx + (int)fp.x - PAN_X, wy + (int)fp.y - PAN_Y, 9, C(120, 50, 8, 40 + (int)(20 * sinf(tm * 7))));
    blendMode(SDL_BLENDMODE_BLEND);
    fcircle(wx + (int)fp.x - PAN_X, wy + (int)fp.y - PAN_Y, 3, C(255, 150, 40));
    ocircle(mx, my, 7 + (int)(3 * sinf(tm * 3)), 2, C(255, 215, 70, 220));
    fcircle(mx, my, 3, C(255, 230, 120));
    if (gfx >= 1) {  // блики солнца на море
        for (int k = 0; k < 36; k++) {
            float px = natF(k, 1) * PAN_W, py = natF(k, 2) * PAN_H;
            if (coastE(ISLE_C + V((px - PAN_W / 2.0f) / panScale(), (py - PAN_H / 2.0f + 16) / panScale())) > -60) continue;
            int al = (int)clampf(70 + 90 * sinf(tm * 2 + k * 1.3f), 0.0f, 200.0f);
            line(wx + px - 6, wy + py, wx + px + 6, wy + py, 1, C(226, 244, 255, al));
        }
        blendMode(SDL_BLENDMODE_ADD);  // солнечное сияние в углу окна
        fcircle(wx + 150, wy + 60, 340, C(70, 50, 16, 12));
        fcircle(wx + 150, wy + 60, 220, C(70, 50, 16, 14));
        fcircle(wx + 150, wy + 60, 110, C(90, 70, 24, 18));
        blendMode(SDL_BLENDMODE_BLEND);
        for (int k = 0; k < 10; k++) {  // дымка у краёв окна: ощущение высоты
            int al = (int)(110 * (1 - k / 10.0f) * (1 - k / 10.0f));
            frect(wx, wy + k * 3, PAN_W, 3, C(150, 190, 230, al));
            frect(wx, wy + PAN_H - 3 - k * 3, PAN_W, 3, C(150, 190, 230, al));
            frect(wx + k * 3, wy, 3, PAN_H, C(150, 190, 230, al));
            frect(wx + PAN_W - 3 - k * 3, wy, 3, PAN_H, C(150, 190, 230, al));
        }
    }
    textC(fnorm, "N", C(255, 255, 255, 220), (float)(wx + PAN_W - 40), (float)(wy + 30));
    fpoly({V(wx + PAN_W - 40.0f, wy + 44.0f), V(wx + PAN_W - 46.0f, wy + 62.0f), V(wx + PAN_W - 34.0f, wy + 62.0f)}, C(255, 255, 255, 220));
    SDL_RenderSetClipRect(ren, nullptr);
    if (gfx >= 1)
        for (int k = 0; k < 14; k++) {  // каменные «зубы» свисают сверху в проём
            int tx = wx + 20 + k * (PAN_W - 40) / 14 + (int)(natF(k, 5) * 30), tw = 40 + (int)(natF(k, 6) * 40), th = 18 + (int)(natF(k, 7) * 40);
            fpoly({V((float)tx, wy - 4.0f), V((float)tx + tw, wy - 4.0f), V(tx + tw * 0.5f, (float)wy + th)}, C(34, 30, 42));
            line((float)tx, (float)wy, tx + tw * 0.5f, (float)wy + th, 1, C(80, 74, 96));
        }
    // ----- парапет (в просветах между балясинами видна панорама) -----
    int py0 = oy + 566;
    frect(ox + 60, py0 + 4, 1480, 40, C(100, 96, 114));
    frect(ox + 60, py0 - 4, 1480, 12, C(152, 148, 168));
    frect(ox + 60, py0 - 4, 1480, 2, C(200, 198, 214));
    for (int bx = 90; bx < 1520; bx += 50) {
        frect(ox + bx, py0 + 8, 14, 30, C(68, 64, 82));
        frect(ox + bx, py0 + 8, 3, 30, C(120, 116, 138));
    }
    frect(ox + 60, py0 + 36, 1480, 8, C(70, 66, 84));
    // ----- площадка -----
    int fy = oy + 606;
    frect(ox, fy, 1600, 404, C(88, 92, 108));
    for (int gx = 0; gx < 1600; gx += 100)
        for (int gy = 606; gy < 1010; gy += 100)
            if (((gx / 100) + (gy / 100)) & 1) frect(ox + gx, oy + gy, 100, min(100, 1010 - gy), C(96, 100, 117));
    for (int gx = 0; gx <= 1600; gx += 100) line((float)(ox + gx), (float)fy, (float)(ox + gx), (float)(oy + 1010), 1, C(66, 70, 88));
    for (int gy = 606; gy <= 1010; gy += 100) line((float)ox, (float)(oy + gy), (float)(ox + 1600), (float)(oy + gy), 1, C(66, 70, 88));
    blendMode(SDL_BLENDMODE_ADD);  // свет из окна ложится на пол
    for (int k = 0; k < 8; k++) frect(ox, fy + k * 24, 1600, 24, C(40, 54, 70, 26 - 3 * k));
    blendMode(SDL_BLENDMODE_BLEND);
    frect(ox, fy, 74, 404, C(30, 28, 38));  // скальные стены по бокам
    frect(ox + 1526, fy, 80, 404, C(30, 28, 38));
    frect(ox + 71, fy, 4, 404, C(76, 70, 92));
    frect(ox + 1525, fy, 4, 404, C(76, 70, 92));
    frect(ox, oy + 1010, 1600, 8, C(62, 58, 78));  // край площадки
    // дорожка к пьедесталу
    frect(ox + 740, oy + 830, 120, 180, C(112, 38, 50));
    frect(ox + 740, oy + 830, 5, 180, C(214, 172, 72));
    frect(ox + 855, oy + 830, 5, 180, C(214, 172, 72));
    for (int yy = 850; yy < 1000; yy += 40) frect(ox + 796, oy + yy, 8, 14, C(190, 140, 70, 180));
    // ----- медпункт слева -----
    frect(ox + MEDBAY.x, oy + MEDBAY.y, MEDBAY.w, MEDBAY.h, C(118, 84, 96, 90));
    orect(ox + MEDBAY.x, oy + MEDBAY.y, MEDBAY.w, MEDBAY.h, C(224, 176, 186), 3);
    int mcx = ox + MEDBAY.x + MEDBAY.w / 2, mcy = oy + MEDBAY.y + MEDBAY.h / 2;
    frect(mcx - 16, mcy - 44, 32, 88, C(250, 250, 252));
    frect(mcx - 44, mcy - 16, 88, 32, C(250, 250, 252));
    frect(mcx - 12, mcy - 40, 24, 80, C(230, 50, 50));
    frect(mcx - 40, mcy - 12, 80, 24, C(230, 50, 50));
    for (int i = 0; i < 2; i++) {  // койки
        int bx = ox + 110 + i * 190, by = oy + 700;
        frect(bx, by, 120, 54, C(190, 200, 214));
        frect(bx, by, 120, 6, C(240, 244, 250));
        frect(bx + 6, by + 8, 34, 38, C(250, 250, 252));
        frect(bx + 44, by + 8, 70, 38, C(120, 170, 210));
    }
    textC(fnorm, L(Pr{"МЕДПУНКТ", "MEDBAY"}), C(230, 236, 244), (float)mcx, (float)(oy + MEDBAY.y + 24));
    // ----- склад справа: ящики -----
    static const int bxs[4][2] = {{1180, 640}, {1260, 644}, {1340, 640}, {1260, 694}};
    for (auto& b : bxs) {
        frect(ox + b[0] + 5, oy + b[1] + 6, 60, 50, C(0, 0, 0, 60));
        frect(ox + b[0], oy + b[1], 60, 50, C(120, 90, 50));
        frect(ox + b[0], oy + b[1], 60, 6, C(160, 124, 76));
        orect(ox + b[0], oy + b[1], 60, 50, C(70, 50, 30), 3);
        line((float)(ox + b[0] + 4), (float)(oy + b[1] + 4), (float)(ox + b[0] + 56), (float)(oy + b[1] + 46), 2, C(90, 66, 38));
    }
    textC(fnorm, L(Pr{"СКЛАД", "STORAGE"}), C(220, 230, 240), (float)(ox + 1310), (float)(oy + 748));
    // ----- радар справа внизу -----
    int rx = ox + (int)RADAR_P.x, ry = oy + (int)RADAR_P.y;
    fcircle(rx, ry, 88, C(24, 28, 38));
    ocircle(rx, ry, 88, 3, C(110, 120, 140));
    fcircle(rx, ry, 78, C(10, 40, 20));
    ocircle(rx, ry, 78, 3, C(40, 200, 80));
    ocircle(rx, ry, 52, 1, C(40, 200, 80));
    ocircle(rx, ry, 26, 1, C(40, 200, 80));
    V sw = vrot(V(78, 0), fmodf(g.t * 90, 360.0f));
    line((float)rx, (float)ry, rx + sw.x, ry + sw.y, 2, C(40, 220, 90));
    V blip(fmodf(g.t * 12, 150.0f) - 75, -24);
    if (vlen(blip) < 74) fcircle((int)(rx + blip.x), (int)(ry + blip.y), 5, C(255, 70, 70));
    textC(fnorm, L(Pr{"РАДАР", "RADAR"}), C(220, 230, 240), (float)rx, (float)(ry + 110));
    // ----- факелы -----
    for (V t : {V(88, 680), V(1512, 680), V(88, 960), V(1512, 960)}) drawTorch(ox + (int)t.x, oy + (int)t.y);
    // ----- пьедестал на возвышении -----
    int dx = ox + (int)CONSOLE_P.x, dy = oy + (int)CONSOLE_P.y;
    ocircle(dx, dy, 118, 3, C(214, 176, 80, 150));
    ocircle(dx, dy, 108, 1, C(214, 176, 80, 110));
    fcircle(dx + 6, dy + 9, 98, C(0, 0, 0, 70));
    fcircle(dx, dy, 92, C(74, 78, 94));
    ocircle(dx, dy, 92, 2, C(166, 170, 190));
    fcircle(dx, dy, 78, C(104, 108, 126));
    ocircle(dx, dy, 78, 2, C(176, 180, 198));
    fcircle(dx, dy, 64, C(132, 136, 154));
    ocircle(dx, dy, 64, 2, C(190, 194, 210));
    fcircle(dx, dy, 52, C(158, 162, 180));
    for (int k = 0; k < 12; k++) {  // светящиеся руны на ступени
        float a = k * 0.5236f;
        int al = (int)clampf(130 + 110 * sinf(tm * 2 + k * 0.9f), 0.0f, 255.0f);
        line(dx + cosf(a) * 58 - sinf(a) * 5, dy + sinf(a) * 58 + cosf(a) * 5, dx + cosf(a) * 58 + sinf(a) * 5, dy + sinf(a) * 58 - cosf(a) * 5, 2, C(80, 210, 255, al));
        line(dx + cosf(a) * 62, dy + sinf(a) * 62, dx + cosf(a) * 74, dy + sinf(a) * 74, 1, C(80, 210, 255, al / 2));
    }
    fellipse(dx - 36, dy - 4, 72, 26, C(40, 40, 52));  // сам пьедестал: основание, колонна, плита
    frect(dx - 20, dy - 30, 40, 34, C(132, 136, 154));
    frect(dx - 20, dy - 30, 7, 34, C(184, 188, 206));
    frect(dx + 13, dy - 30, 7, 34, C(88, 92, 110));
    for (int k = 0; k < 3; k++) line((float)(dx - 14), (float)(dy - 24 + k * 9), (float)(dx + 14), (float)(dy - 24 + k * 9), 1, C(96, 100, 120));
    fellipse(dx - 28, dy - 40, 56, 20, C(176, 180, 198));
    fellipse(dx - 22, dy - 37, 44, 13, C(120, 124, 142));
    blendMode(SDL_BLENDMODE_ADD);
    fellipse(dx - 24, dy - 38, 48, 14, C(40, 120, 200, 50 + (int)(24 * sinf(tm * 2.4f))));
    blendMode(SDL_BLENDMODE_BLEND);
    if (vdist(g.p, CONSOLE_P) >= 110) textC(fnorm, L(Pr{"АРТЕФАКТ", "ARTIFACT"}), C(190, 235, 255), (float)dx, (float)(dy + 112));
    drawBaseArtifact(dx, dy - 96);
}

static void drawCave(V cam) {
    int mode = g.mode;
    int ox = (int)(-cam.x), oy = (int)(-cam.y);
    if (GEO[mode].has) {
        drawGeo(mode, ox, oy);
    } else {
        frect(0, 0, W + 500, H + 500, C(8, 6, 12));
        frect(ox, oy, SIZE_W[mode], SIZE_H[mode], FLOORC[mode]);
        orect(ox, oy, SIZE_W[mode], SIZE_H[mode], C(95, 85, 105), 8);
    }
    if (mode == 4) {
        static const int rk[6][3] = {{250, 300, 40}, {1100, 350, 50}, {400, 700, 35}, {1000, 750, 45}, {700, 450, 30}, {180, 850, 40}};
        for (auto& r : rk) {
            fcircle(ox + r[0], oy + r[1], r[2], C(70, 50, 32));
            fcircle(ox + r[0] - 6, oy + r[1] - 6, r[2] - 12, C(115, 88, 60));
        }
        drawHeli(ox + 1000, oy + 560, 1.4f);  // разбитый вертолёт с запиской
        for (auto& nt : g.caves[4].notes) {
            int x = (int)(ox + nt.p.x), y = (int)(oy + nt.p.y);
            frect(x - 14, y - 10, 28, 20, C(236, 226, 196));
            orect(x - 14, y - 10, 28, 20, C(120, 90, 60), 2);
            line(x - 8, y - 3, x + 8, y - 3, 2, C(90, 70, 50));
            line(x - 8, y + 3, x + 4, y + 3, 2, C(90, 70, 50));
        }
    } else if (mode == 6) {
        drawBaseMountain(cam);
    }
    for (auto& c : g.caves[mode].chests)
        if (!c.got) drawChestAt(sx(c.p, cam), sy(c.p, cam), c);
    for (auto& po : PORTALS[mode]) {
        int px = sx(po.pos, cam), py = sy(po.pos, cam);
        bool blue = !strcmp(po.key, "lab") || !strcmp(po.key, "fwd");
        fcircle(px, py, 45, blue ? C(60, 110, 200) : C(40, 160, 80));
        textC(fnorm, L(plabel(po.key)), C(255, 255, 255), px, py + (po.pos.y < 200 ? 65 : -55));
    }
}


// ---------- персонажи, свет, интерфейс ----------
struct Ending {
    Pr title, body;
};
static const Ending ENDINGS[3] = {
    {{"", ""}, {"", ""}},
    {{"ТЫ СПАС ПАССАЖИРОВ", "YOU SAVED THE PASSENGERS"},
     {"Ты направил аварийную энергию базы на маяк. Самолёт нашёл полосу и благополучно сел, все на борту остались живы. Тимми не успели вылечить. Многие спасены, но ты всегда будешь думать о том, кого не смог спасти.",
      "You sent the base's emergency power to the beacon. The plane found the runway and landed safely, and everyone on board lived. Timmy could not be treated in time. Many were saved, but you will always wonder about the one you could not."}},
    {{"ТЫ СПАС ТИММИ", "YOU SAVED TIMMY"},
     {"Ты направил всю энергию в алтарь лаборатории. Тимми открыл глаза и улыбнулся. Над головой огни самолёта растворились в облаках. Одна жизнь спасена, многие потеряны.",
      "You sent all the power to the laboratory altar. Timmy opened his eyes and smiled. Overhead, the lights of the plane faded into the clouds. One life was saved, and many others were lost."}},
};

struct JoyState {
    bool on = false;
    int id = -1;
    V o, knob;
};

static float g_fps = 0;

// ---------- окно инвентаря ----------
struct InvSlot {
    int kind, id;  // kind: 0 оружие, 1 бросаемое (id = 0 молотов / 1 взрывчатка), 2 закрыть, 3 просто предмет
    Rc r;
};
struct InvChip {
    string label, cnt;
    Col col;
    int thr;  // -1 — не выбирается
};
static vector<int> invWeapons() {  // оружия, существующие на этой сложности
    vector<int> r = {W_FISTS, W_OLDAXE, W_AXE, W_BOW, W_PISTOL, W_SLING, W_MACHETE, W_SPEAR, W_SPRAY};
    if (hardItems()) {
        r.push_back(W_KATANA);
        r.push_back(W_FLARE);
    }
    if (coreItems()) r.push_back(W_CHAINSAW);
    if (diff == DF_CORE) r.push_back(W_XBOW);
    return r;
}
static vector<InvChip> invChips() {
    vector<InvChip> r;
    r.push_back({T("it_molo"), "x" + to_string(g.molo), C(255, 150, 40), 0});
    if (coreItems() || g.expl > 0) r.push_back({T("it_expl"), "x" + to_string(g.expl), C(240, 210, 60), 1});
    r.push_back({T("it_lighter"), g.lighter ? T("li_on") : T("li_off"), C(255, 190, 70), 2});
    if (g.flashlight) r.push_back({T("it_flash"), g.flashOn ? T("li_on") : T("li_off"), C(240, 240, 170), 5});
    if (g.bars > 0) r.push_back({T("it_bar"), "x" + to_string(g.bars), C(230, 170, 90), 3});    // нажми — съесть
    if (g.sodas > 0) r.push_back({T("it_soda"), "x" + to_string(g.sodas), C(90, 190, 240), 4});  // нажми — выпить
    r.push_back({T("arrows"), to_string(g.arrows), C(200, 200, 215), -1});
    r.push_back({T("bullets"), to_string(g.bullets), C(200, 200, 215), -1});
    r.push_back({T("acorns"), to_string(g.acorns), C(190, 150, 90), -1});
    if (hardItems() || g.flares > 0) r.push_back({T("it_flares"), to_string(g.flares), C(255, 110, 80), -1});
    r.push_back({T("it_wood"), to_string(g.wood), C(190, 140, 80), -1});
    r.push_back({fmt(T("it_rocks"), g.rocks), "", C(180, 180, 185), -1});
    r.push_back({T("it_armor"), to_string((int)g.armor) + "%", C(110, 170, 255), -1});
    if (g.stealth > 0) r.push_back({T("it_stealth"), to_string((int)g.stealth) + "%", C(80, 210, 100), -1});
    if (g.climb) r.push_back({T("it_climb"), "", C(150, 190, 235), -1});
    if (g.scuba) r.push_back({T("it_scuba"), "", C(70, 150, 230), -1});
    if (g.card) r.push_back({T("it_card"), "", C(120, 220, 140), -1});
    if (g.gold) r.push_back({T("it_gold"), "", C(255, 215, 80), -1});
    return r;
}
static vector<InvSlot> invSlots() {
    vector<InvSlot> s;
    int m = (int)(W * 0.03f), px = m, py = m, pw = W - 2 * m, ph = H - 2 * m, pad = 16, gap = 12;
    int titleH = fbig.h + 24, hdr = fnorm.h + 14, closeH = fbig.h + 24;
    vector<int> ws = invWeapons();
    vector<InvChip> chips = invChips();
    int cols = W > H ? 5 : 3, rows = ((int)ws.size() + cols - 1) / cols;
    int cw = (pw - 2 * pad - (cols - 1) * gap) / cols;
    int free0 = ph - titleH - 2 * hdr - closeH - 4 * pad;
    int ch = min(170, (int)(free0 * 0.55f - (rows - 1) * gap) / rows);
    int y = py + titleH + hdr;
    for (size_t i = 0; i < ws.size(); i++)
        s.push_back({0, ws[i], {px + pad + ((int)i % cols) * (cw + gap), y + ((int)i / cols) * (ch + gap), cw, ch}});
    y += rows * (ch + gap) + hdr;
    int cols2 = W > H ? 4 : 2, rows2 = ((int)chips.size() + cols2 - 1) / cols2;
    int cw2 = (pw - 2 * pad - (cols2 - 1) * gap) / cols2;
    int closeTop = py + ph - closeH - pad;
    int ch2 = min(fnorm.h * 2 + 10, (closeTop - y - pad) / max(1, rows2) - gap);
    for (size_t i = 0; i < chips.size(); i++)
        s.push_back({chips[i].thr >= 0 ? 1 : 3, (int)i, {px + pad + ((int)i % cols2) * (cw2 + gap), y + ((int)i / cols2) * (ch2 + gap), cw2, ch2}});
    s.push_back({2, 0, {px + pw / 4, closeTop, pw / 2, closeH}});
    return s;
}
static void invTap(V pos) {
    for (auto& sl : invSlots()) {
        if (!inRc(pos.x, pos.y, sl.r)) continue;
        if (sl.kind == 0 && hasWeapon(sl.id)) {
            g.cur = sl.id;
            say(fmt(T("weapon"), L(WEAPONS[sl.id].name)));
            play(S_CLICK);
            g.inv_open = false;
        } else if (sl.kind == 1) {
            int th = invChips()[sl.id].thr;
            play(S_CLICK);
            if (th == 2) {
                g.lighter = !g.lighter;  // зажигалку можно включать и выключать
            } else if (th == 5) {
                g.flashOn = !g.flashOn;  // фонарик включается и выключается
            } else if (th == 3 || th == 4) {
                useSnack(th == 4);  // батончик / газировка; окно остаётся открытым
            } else {
                g.thr = th;
                g.inv_open = false;
            }
        } else if (sl.kind == 2) {
            play(S_CLICK);
            g.inv_open = false;
        }
        return;
    }
}
static void drawInventory() {
    int m = (int)(W * 0.03f), pw = W - 2 * m, ph = H - 2 * m;
    frect(0, 0, W + 500, H + 500, C(0, 0, 0, 170));
    frect(m, m, pw, ph, C(22, 28, 40));
    orect(m, m, pw, ph, C(150, 170, 200), 3);
    textC(fbig, T("inv_title"), C(255, 230, 140), W / 2.0f, m + fbig.h * 0.8f);
    vector<InvChip> chips = invChips();
    auto slots = invSlots();
    int hdrY = slots[0].r.y - fnorm.h - 8;
    text(fnorm, T("inv_weapons"), m + 16, hdrY, C(170, 190, 220));
    bool shown = false;
    for (auto& sl : slots) {
        const Rc& r = sl.r;
        if (sl.kind == 0) {
            bool own = hasWeapon(sl.id), eq = own && g.cur == sl.id;
            frect(r.x, r.y, r.w, r.h, own ? (eq ? C(50, 105, 70) : C(45, 60, 82)) : C(30, 34, 42));
            orect(r.x, r.y, r.w, r.h, eq ? C(255, 230, 120) : C(110, 125, 150), eq ? 4 : 2);
            if (own) {
                const Weapon& w = WEAPONS[sl.id];
                drawWeaponIcon(sl.id, r.x + r.w / 2, r.y + (int)(r.h * 0.36f), (int)(r.h * 0.24f));
                textC(fsmall, L(w.name), C(240, 240, 240), r.x + r.w / 2.0f, r.y + r.h * 0.68f);
                string st = fmt(T("inv_dmg"), (int)w.dmg);
                if (w.ammo) st += "  |  " + to_string(ammoRef(w.ammo));
                textC(fsmall, st, C(190, 205, 225), r.x + r.w / 2.0f, r.y + r.h * 0.88f);
            } else {
                textC(fbig, "?", C(90, 100, 120), r.x + r.w / 2.0f, r.y + r.h / 2.0f);
            }
        } else if (sl.kind == 1 || sl.kind == 3) {
            if (!shown) {
                shown = true;
                text(fnorm, T("inv_items"), m + 16, r.y - fnorm.h - 8, C(170, 190, 220));
            }
            const InvChip& c = chips[sl.id];
            bool sel = sl.kind == 1 && (c.thr == 2 ? g.lighter : (c.thr == 5 ? g.flashOn : g.thr == c.thr));
            frect(r.x, r.y, r.w, r.h, sel ? C(70, 90, 60) : C(38, 46, 62));
            orect(r.x, r.y, r.w, r.h, sel ? C(255, 230, 120) : C(90, 105, 130), sel ? 4 : 2);
            frect(r.x + 8, r.y + r.h / 2 - 6, 12, 12, c.col);
            text(fnorm, c.label, r.x + 28, r.y + (r.h - fnorm.h) / 2, C(235, 235, 235));
            if (!c.cnt.empty()) textC(fnorm, c.cnt, c.col, r.x + r.w * 0.86f, r.y + r.h / 2.0f);
        } else {
            frect(r.x, r.y, r.w, r.h, C(110, 40, 40));
            orect(r.x, r.y, r.w, r.h, C(230, 200, 200), 3);
            textC(fbig, T("inv_close"), C(255, 255, 255), r.x + r.w / 2.0f, r.y + r.h / 2.0f);
        }
    }
}

// ---------- свет зажигалки ----------
static const int LIGHTER_ALPHA = 77;  // прозрачность цветных кругов 70% (непрозрачность 30%)
static void drawSoftLight(int tx, int ty, int r, float k) {  // обычное мягкое освещение, без цвета костра
    int v = (int)(8 * k);
    if (v <= 0) return;
    if (texRad) {  // один градиентный диск вместо десяти кругов
        radialLight(tx, ty, r, C(min(255, v * 10), min(255, v * 10), min(255, v * 10)));
        return;
    }
    blendMode(SDL_BLENDMODE_ADD);
    for (int i = 0; i < 10; i++) fcircle(tx, ty, (int)(r * (1 - i / 10.0f)), C(v, v, v));
    blendMode(SDL_BLENDMODE_BLEND);
}
// направленный луч фонарика: конус света туда, куда смотрит и идёт игрок
static void drawFlashBeam(int px, int py, float k, bool cave) {
    V d = g.face;
    if (vlen(d) < 0.01f) d = V(0, 1);
    float base = atan2f(d.y, d.x), R = cave ? 520.0f : 600.0f;
    if (texCone && texRad) {  // конус — готовая текстура, поворачиваем и растягиваем одним вызовом
        SDL_SetTextureColorMod(texCone, (Uint8)min(255, (int)(96 * k)), (Uint8)min(255, (int)(96 * k)), (Uint8)min(255, (int)(60 * k)));
        SDL_SetTextureAlphaMod(texCone, 255);
        SDL_SetTextureBlendMode(texCone, SDL_BLENDMODE_ADD);
        int dh = (int)(R * CONE_SPAN);
        SDL_Rect dst = {px, py - dh / 2, (int)R, dh};
        SDL_Point pivot = {0, dh / 2};
        SDL_RenderCopyEx(ren, texCone, nullptr, &dst, base * 57.2957795f, &pivot, SDL_FLIP_NONE);
        radialLight(px, py, 64, C((int)(54 * k), (int)(54 * k), (int)(36 * k)));
        return;
    }
    blendMode(SDL_BLENDMODE_ADD);
    const float half[2] = {0.42f, 0.22f};  // широкий мягкий край и яркая сердцевина
    for (int hi = 0; hi < 2; hi++)
        for (int i = 0; i < 6; i++) {
            float rr = R * (1 - i / 6.0f) * (hi == 0 ? 0.88f : 1.0f);
            V poly[10];
            poly[0] = V((float)px, (float)py);
            const int seg = 8;
            for (int sg = 0; sg <= seg; sg++) {
                float an = base - half[hi] + 2 * half[hi] * sg / seg;
                poly[1 + sg] = V(px + cosf(an) * rr, py + sinf(an) * rr);
            }
            fpolyCore(poly, 10, C((int)(8 * k), (int)(8 * k), (int)(5 * k)));
        }
    for (int i = 0; i < 6; i++) fcircle(px, py, (int)(64 * (1 - i / 6.0f)), C((int)(9 * k), (int)(9 * k), (int)(6 * k)));
    blendMode(SDL_BLENDMODE_BLEND);
}
static void drawLighterGlow(int px, int py, float k, bool cave) {
    drawSoftLight(px, py, cave ? 165 : 185, k);  // дальше — лёгкое освещение
    float fl = 1 + 0.05f * sinf(g.t * 17);
    int a = (int)(LIGHTER_ALPHA * k);
    if (a > 0) {  // вблизи — два тёплых полупрозрачных круга
        fcircle(px, py, (int)(72 * fl), C(255, 120, 30, a));
        fcircle(px, py, (int)(42 * fl), C(255, 205, 80, a));
    }
}
// конус рассеивания тумана фонариком: вложенные сектора (шире и короче — туман остаётся гуще; узкая яркая сердцевина — чисто)
struct FogConeLayer {
    float half, range, f;  // половина угла (рад), длина в долях луча, доля оставшегося тумана
};
static const FogConeLayer FOG_CONE[4] = {{0.46f, 0.80f, 0.70f}, {0.36f, 0.88f, 0.45f}, {0.27f, 0.95f, 0.20f}, {0.18f, 1.00f, 0.0f}};
static const float FLASH_R_OUT = 600.0f;  // длина луча на поверхности (как в drawFlashBeam)
// доля тумана, оставшегося в точке (x, y) после луча фонарика с вершиной (px, py), направлением base и длиной cR
static float fogConeFrac(float x, float y, float px, float py, float base, float cR) {
    float dx = x - px, dy = y - py, dist = sqrtf(dx * dx + dy * dy);
    if (dist < 1) return 0.0f;
    float da = fabsf(angDiff(atan2f(dy, dx), base)), f = 1.0f;
    for (auto& cl : FOG_CONE)
        if (dist < cl.range * cR && da < cl.half) f = min(f, cl.f);
    return f;
}
// слой тумана; с зажигалкой вокруг игрока в радиусе R туман рассеивается, а с включённым фонариком
// ещё и по всему конусу луча (cone = true; cbase — направление, cR — длина луча)
static void fogLayer(int ua, bool carve, int cx, int cy, int R, bool cone = false, float cbase = 0, float cR = 0) {
    if (!carve) {
        frect(-50, -50, W + 500, H + 500, C(150, 170, 190, ua));
        return;
    }
    const float rr[3] = {(float)R, R * 0.8f, R * 0.6f}, am[3] = {0.6f, 0.25f, 0.0f};
    float d1x[4], d1y[4], d2x[4], d2y[4];
    for (int i = 0; i < 4; i++) {
        d1x[i] = cosf(cbase - FOG_CONE[i].half);
        d1y[i] = sinf(cbase - FOG_CONE[i].half);
        d2x[i] = cosf(cbase + FOG_CONE[i].half);
        d2y[i] = sinf(cbase + FOG_CONE[i].half);
    }
    struct Iv {
        float l, r, f;
    };
    static vector<SDL_Rect> bk[8];
    int bkA[8], nBk = 0;
    for (int y = 0; y < H; y += 8) {
        float dy = y + 4 - cy;
        Iv iv[8];
        int n = 0;
        for (int i = 0; i < 3; i++)
            if (fabsf(dy) < rr[i]) {
                float hw = (float)(int)sqrtf(rr[i] * rr[i] - dy * dy);
                if (hw > 0) iv[n++] = {cx - hw, cx + hw, am[i]};
            }
        if (cone)
            for (int i = 0; i < 4; i++) {
                float rng = FOG_CONE[i].range * cR;
                if (fabsf(dy) >= rng) continue;
                float hw = sqrtf(rng * rng - dy * dy), l = cx - hw, r = cx + hw;
                bool ok = true;
                // граничные лучи сектора: a * qx + c >= 0 (qx — смещение от вершины по x)
                float as[2] = {-d1y[i], d2y[i]}, cs[2] = {d1x[i] * dy, -d2x[i] * dy};
                for (int k = 0; k < 2 && ok; k++) {
                    if (fabsf(as[k]) < 1e-6f) ok = cs[k] >= 0;
                    else if (as[k] > 0) l = max(l, cx - cs[k] / as[k]);
                    else r = min(r, cx - cs[k] / as[k]);
                }
                if (ok && r > l) iv[n++] = {l, r, FOG_CONE[i].f};
            }
        float bp[20];
        int nb = 0;
        bp[nb++] = 0;
        bp[nb++] = (float)W;
        for (int i = 0; i < n; i++) {
            if (iv[i].l > 0 && iv[i].l < W) bp[nb++] = iv[i].l;
            if (iv[i].r > 0 && iv[i].r < W) bp[nb++] = iv[i].r;
        }
        sort(bp, bp + nb);
        int runX = 0, runA = -1;
        auto emit = [&](int x0, int x1, int al) {  // кусок строки кладём в корзину своей плотности
            int bi = 0;
            while (bi < nBk && bkA[bi] != al) bi++;
            if (bi == nBk) {
                if (nBk >= 8) {
                    frect(x0, y, x1 - x0, 8, C(150, 170, 190, al));
                    return;
                }
                bkA[nBk++] = al;
                bk[bi].clear();
            }
            bk[bi].push_back(SDL_Rect{x0, y, x1 - x0, 8});
        };
        for (int j = 0; j + 1 < nb; j++) {
            float mid = (bp[j] + bp[j + 1]) * 0.5f, f = 1.0f;
            for (int i = 0; i < n; i++)
                if (mid >= iv[i].l && mid <= iv[i].r) f = min(f, iv[i].f);
            int a = (int)(ua * f), x1 = (int)bp[j + 1];
            if (a != runA) {  // соседние куски с одинаковой плотностью склеиваем
                if (runA > 0 && (int)bp[j] > runX) emit(runX, (int)bp[j], runA);
                runX = (int)bp[j];
                runA = a;
            }
            if (j + 2 >= nb && runA > 0 && x1 > runX) emit(runX, x1, runA);
        }
    }
    for (int i = 0; i < nBk; i++) {  // по одному вызову на уровень плотности
        setc(C(150, 170, 190, bkA[i]));
        if (!bk[i].empty()) SDL_RenderFillRects(ren, bk[i].data(), (int)bk[i].size());
    }
}
static void drawTorchLight(int tx, int ty, int r, float k = 1.0f) {
    if (texRad) {  // один градиентный диск вместо десяти кругов
        radialLight(tx, ty, r, C(min(255, (int)(120 * k)), min(255, (int)(90 * k)), min(255, (int)(40 * k))));
        return;
    }
    blendMode(SDL_BLENDMODE_ADD);
    for (int i = 0; i < 10; i++) fcircle(tx, ty, (int)(r * (1 - i / 10.0f)), C((int)(12 * k), (int)(9 * k), (int)(4 * k)));
    blendMode(SDL_BLENDMODE_BLEND);
}
// ночной туман: чем ярче костёр, тем он слабее
static void drawNightFog(V cam, float dk) {
    float k = (1 - 0.8f * clampf(g.fire / 100.0f, 0.0f, 1.0f)) * dk;  // плавно появляется на закате
    int ua = (int)(70 * k), lpx = sx(g.p, cam), lpy = sy(g.p, cam);
    V fd = g.face;
    if (vlen(fd) < 0.01f) fd = V(0, 1);
    float fbase = atan2f(fd.y, fd.x);
    // зажигалка рассеивает туман вокруг игрока, а фонарик ещё и по всей длине и площади своего светового конуса
    if (ua > 0) fogLayer(ua, g.lighter || g.flashOn, lpx, lpy, 170, g.flashOn, fbase, FLASH_R_OUT);
    if (gfx < 2) return;
    const int cell = 480;
    int gx0 = (int)floorf(cam.x / cell) - 1, gy0 = (int)floorf(cam.y / cell) - 1;
    for (int gy = gy0; gy <= gy0 + H / cell + 2; gy++)
        for (int gx = gx0; gx <= gx0 + W / cell + 2; gx++) {
            unsigned h = (unsigned)gx * 73856093u ^ (unsigned)gy * 19349663u;
            float jx = (float)(h % 200) - 100, jy = (float)((h >> 8) % 200) - 100;
            float dr = sinf(g.t * 0.15f + (h % 628) / 100.0f) * 60;
            int x = (int)(gx * cell + cell / 2 + jx + dr - cam.x), y = (int)(gy * cell + cell / 2 + jy - cam.y);
            int al = (int)(30 * k);
            if (g.lighter || g.flashOn) al = (int)(al * clampf((hypotf((float)(x - lpx), (float)(y - lpy)) - 150) / 220.0f, 0.0f, 1.0f));
            if (g.flashOn && al > 0) {  // клочья тумана внутри луча фонарика тоже рассеиваются
                float pr = 0.6f * (240 + (int)(h % 60)), fmin = fogConeFrac((float)x, (float)y, (float)lpx, (float)lpy, fbase, FLASH_R_OUT), fsum = fmin;
                for (int k = 0; k < 8; k++) {
                    float f = fogConeFrac(x + cosf(k * 0.7854f) * pr, y + sinf(k * 0.7854f) * pr, (float)lpx, (float)lpy, fbase, FLASH_R_OUT);
                    fmin = min(fmin, f);
                    fsum += f;
                }
                al = (int)(al * (0.5f * fmin + 0.5f * fsum / 9.0f));
            }
            if (al > 0) fcircle(x, y, 240 + (int)(h % 60), C(185, 200, 215, al));
        }
}
// ---------- погода: рисование ----------
static float pmod(float a, float m) {
    float r = fmodf(a, m);
    return r < 0 ? r + m : r;
}
static void drawStormFog(V cam, float st) {  // туман грозы: виден и днём
    if (st <= 0.01f) return;
    frect(-50, -50, W + 500, H + 500, C(165, 178, 192, (int)(46 * st)));
    if (gfx < 2) return;
    const int cell = 520;
    int gx0 = (int)floorf(cam.x / cell) - 1, gy0 = (int)floorf(cam.y / cell) - 1;
    for (int gy = gy0; gy <= gy0 + H / cell + 2; gy++)
        for (int gx = gx0; gx <= gx0 + W / cell + 2; gx++) {
            unsigned h = (unsigned)gx * 2246822519u ^ (unsigned)gy * 3266489917u;
            float jx = (float)(h % 240) - 120, jy = (float)((h >> 8) % 240) - 120;
            float dr = sinf(g.t * 0.2f + (h % 628) / 100.0f) * 90;
            int x = (int)(gx * cell + cell / 2 + jx + dr - cam.x), y = (int)(gy * cell + cell / 2 + jy - cam.y);
            fcircle(x, y, 260 + (int)(h % 70), C(175, 188, 202, (int)(26 * st)));
        }
}
static void drawWeather(V cam) {
    const Weather& w = g.wx;
    float rainI = w.rain * (1.0f - w.snow), snowI = w.rain * w.snow, bz = blizzardK();  // в зимнем биоме дождь заменяется снегом
    if (rainI > 0.01f) frect(-50, -50, W + 500, H + 500, C(96, 102, 112, (int)(70 * rainI)));  // лёгкий серый оттенок
    if (w.wind > 0.02f) {  // белые полосочки потоков воздуха летят по карте
        int n = (gfx >= 1 ? 16 : 8) + (int)((gfx >= 1 ? 44 : 20) * w.wind);
        for (int i = 0; i < n; i++) {
            unsigned h = (unsigned)(i + 1) * 2654435761u;
            float f1 = (h & 1023) / 1023.0f, f2 = ((h >> 10) & 1023) / 1023.0f, f3 = ((h >> 20) & 511) / 511.0f;
            float spd = (380 + 520 * w.wind) * (0.7f + 0.6f * f3), len = (50 + 130 * f3) * (0.6f + 0.6f * w.wind);
            float x = pmod(f1 * (W + 700) + g.t * spd - cam.x * 0.9f, W + 700.0f) - 350;
            float y = pmod(f2 * (H + 200) - cam.y * 0.9f, H + 200.0f) - 100;
            float wv = sinf(g.t * 2 + i) * 6;
            int a = (int)((70 + 70 * f3) * min(1.0f, w.wind * 1.4f)), th = f3 > 0.6f ? 2 : 1;
            Col c = C(255, 255, 255, a);
            line(x, y, x + len * 0.5f, y + wv, th, c);
            line(x + len * 0.5f, y + wv, x + len, y + len * 0.1f, th, c);
        }
    }
    if (rainI > 0.01f) {  // капли дождя; ветер наклоняет их
        int n = (gfx >= 1 ? 90 : 40) + (int)((gfx >= 1 ? 300 : 120) * rainI);
        float slant = 0.12f + 0.4f * w.wind;
        Col c = C(195, 212, 235, (int)(90 + 90 * rainI));
        for (int i = 0; i < n; i++) {
            unsigned h = (unsigned)(i + 7) * 2246822519u;
            float f1 = (h & 1023) / 1023.0f, f2 = ((h >> 10) & 1023) / 1023.0f, f3 = ((h >> 20) & 511) / 511.0f;
            float spd = (1000 + 600 * rainI) * (0.8f + 0.4f * f3), len = 12 + 16 * rainI + 8 * f3;
            float y = pmod(f2 * (H + 200) + g.t * spd, H + 200.0f) - 100;
            float x = f1 * (W + 500) - 250 + (y - H / 2.0f) * slant;
            line(x, y, x + len * slant, y + len, 1, c);
        }
    }
    if (snowI > 0.01f) {  // снегопад: мягкие хлопья разной глубины медленно кружатся
        frect(-50, -50, W + 500, H + 500, C(205, 222, 242, (int)(40 * snowI)));
        int n = (gfx >= 1 ? 70 : 30) + (int)((gfx >= 1 ? 240 : 90) * snowI);
        for (int i = 0; i < n; i++) {
            unsigned h = (unsigned)(i + 11) * 2654435761u;
            float f1 = (h & 1023) / 1023.0f, f2 = ((h >> 10) & 1023) / 1023.0f, f3 = ((h >> 20) & 511) / 511.0f;
            float z = 0.6f + 0.9f * f3, spd = (45 + 50 * z) * (1 + 0.8f * bz);
            float y = pmod(f2 * (H + 200) + g.t * spd, H + 200.0f) - 100;
            float x = pmod(f1 * (W + 300) + sinf(g.t * 0.7f + f3 * 20) * 26 * z + g.t * (8 + 40 * bz) * z, W + 300.0f) - 150;
            fcircle((int)x, (int)y, 1 + (int)(z * 1.8f), C(250, 252, 255, (int)(150 + 80 * f3)));
        }
    }
    if (bz > 0.01f) {  // метель: белая пелена и быстрые полосы снега
        frect(-50, -50, W + 500, H + 500, C(232, 240, 248, (int)(105 * bz)));
        int n = (gfx >= 1 ? 50 : 24) + (int)((gfx >= 1 ? 170 : 70) * bz);
        for (int i = 0; i < n; i++) {
            unsigned h = (unsigned)(i + 23) * 2246822519u;
            float f1 = (h & 1023) / 1023.0f, f2 = ((h >> 10) & 1023) / 1023.0f, f3 = ((h >> 20) & 511) / 511.0f;
            float spd = 1100 + 700 * f3, len = 26 + 60 * f3;
            float x = pmod(f1 * (W + 700) + g.t * spd, W + 700.0f) - 350;
            float y = f2 * H + sinf(g.t * 1.7f + i) * 14;
            line(x - len, y - len * 0.2f, x, y, f3 > 0.7f ? 2 : 1, C(255, 255, 255, (int)((120 + 90 * f3) * bz)));
        }
    }
    if (w.flash > 0.01f) frect(-50, -50, W + 500, H + 500, C(235, 240, 255, (int)(190 * w.flash)));  // вспышка молнии
    if (w.bolt > 0) {  // сам разряд: ломаная линия с веткой и свечением
        unsigned sd = w.seed;
        auto r01 = [&]() {
            sd = sd * 1664525u + 1013904223u;
            return (float)(sd >> 8) / 16777216.0f;
        };
        const int seg = 9;
        V pts[seg + 1];
        float x = W * w.boltX, segH = (H * w.boltY + 10) / seg;
        for (int i = 0; i <= seg; i++) {
            pts[i] = V(x, -10 + i * segH);
            x += (r01() - 0.5f) * 70;
        }
        float side = (w.seed & 1) ? 1.0f : -1.0f;
        V b1 = V(pts[4].x + 55 * side, pts[4].y + 45), b2 = V(b1.x + 35 * side, b1.y + 65);
        float a = clampf(w.bolt / 0.12f, 0.0f, 1.0f);
        for (int pass = 0; pass < 3; pass++) {
            int th = pass == 0 ? 11 : (pass == 1 ? 5 : 2);
            Col c = pass == 0 ? C(170, 190, 255, (int)(60 * a)) : (pass == 1 ? C(215, 228, 255, (int)(150 * a)) : C(255, 255, 255, (int)(255 * a)));
            for (int i = 0; i < seg; i++) line(pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y, th, c);
            line(pts[4].x, pts[4].y, b1.x, b1.y, max(1, th - 1), c);
            line(b1.x, b1.y, b2.x, b2.y, max(1, th - 1), c);
        }
    }
}
// ---------- оружие в руке: покой, замах и удар, натяжение тетивы, отдача и вспышка ----------
static void drawHeld(int pcx, int pcy) {
    V f = g.face;
    if (vlen(f) < 0.01f) f = V(0, 1);
    f = vnorm(f);
    V n(-f.y, f.x), P((float)pcx, (float)pcy);
    int wi = g.cur;
    const Weapon& w = WEAPONS[wi];
    float u = g.atk_t > 0 ? 1.0f - g.atk_t / max(0.01f, g.atk_dur) : -1.0f;  // ход удара 0..1, -1 — не бьёт
    float s = g.atk_flip ? -1.0f : 1.0f, bob = sinf(g.t * 3.0f) * 1.2f;
    auto ease = [](float k) { k = clampf(k, 0.0f, 1.0f); return k * k * (3 - 2 * k); };
    auto outc = [](float k) { k = clampf(k, 0.0f, 1.0f); return 1 - (1 - k) * (1 - k) * (1 - k); };
    auto ln = [&](V a, V b, int th, Col c) { line(a.x, a.y, b.x, b.y, th, c); };
    auto hand = [&](V q) { fcircle((int)q.x, (int)q.y, 4, C(232, 205, 165)); };
    const Col skin = C(240, 220, 180), wood = C(120, 84, 48);
    auto flash = [&](V tip, float R, Col outer, Col inner) {  // вспышка дула
        vector<V> pts;
        for (int i = 0; i < 10; i++) pts.push_back(tip + vrot(f, i * 36.0f) * (i % 2 ? R * 0.45f : R));
        fpoly(pts, outer);
        fcircle((int)tip.x, (int)tip.y, max(2, (int)(R * 0.35f)), inner);
        fpoly({tip + n * (R * 0.18f), tip + f * (R * 1.9f), tip - n * (R * 0.18f)}, C(255, 235, 170, 190));
    };
    bool melee = wi == W_OLDAXE || wi == W_AXE || wi == W_MACHETE || wi == W_KATANA;
    if (melee) {  // замах и рубящий удар с дугой-следом
        float idleA = 50.0f, a0 = -105.0f * s, a1 = 85.0f * s, ang, k = -1;
        if (u < 0) ang = idleA + bob * 2;
        else if (u < 0.28f) ang = idleA + (a0 - idleA) * outc(u / 0.28f);
        else {
            k = (u - 0.28f) / 0.72f;
            ang = a0 + (a1 - a0) * outc(k);
        }
        V H = P + f * 8 + n * 10, d = vrot(f, ang), nn(-d.y, d.x);
        float reach = wi == W_KATANA ? 62.0f : (wi == W_MACHETE ? 54.0f : 46.0f);
        if (k >= 0 && k < 0.95f)
            for (int j = 0; j < 5; j++) {  // полупрозрачный след клинка
                float aj0 = ang - (a1 - a0) * 0.06f * j, aj1 = ang - (a1 - a0) * 0.06f * (j + 1);
                V d0 = vrot(f, aj0), d1 = vrot(f, aj1);
                fpoly({H + d0 * 22, H + d0 * reach, H + d1 * reach, H + d1 * 22}, C(255, 255, 255, (int)(150 * (1 - j / 5.0f) * (1 - k * 0.6f))));
            }
        ln(P + n * 6, H, 5, skin);
        if (wi == W_OLDAXE || wi == W_AXE) {
            float L = wi == W_AXE ? 36.0f : 30.0f;
            ln(H, H + d * L, 4, wood);
            Col hc = wi == W_AXE ? C(200, 206, 216) : C(150, 130, 110);
            fpoly({H + d * (L - 14) + nn * 3, H + d * (L - 14) + nn * 14, H + d * (L + 2) + nn * 15, H + d * (L + 2) + nn * 3}, hc);
            if (wi == W_AXE) fpoly({H + d * (L - 14) - nn * 3, H + d * (L - 14) - nn * 12, H + d * (L + 2) - nn * 13, H + d * (L + 2) - nn * 3}, hc);
            ln(H + d * (L - 14) + nn * 14, H + d * (L + 2) + nn * 15, 2, C(250, 250, 255));  // блик на лезвии
        } else if (wi == W_MACHETE) {
            ln(H - d * 4, H + d * 8, 5, C(60, 44, 34));
            fpoly({H + d * 8 + nn * 3, H + d * 34 + nn * 7, H + d * 48 + nn * 1, H + d * 34 - nn * 4, H + d * 8 - nn * 3}, C(196, 204, 214));
            ln(H + d * 10 + nn * 2, H + d * 44, 1, C(250, 252, 255));
        } else {  // катана: длинный слегка изогнутый клинок
            ln(H - d * 5, H + d * 9, 4, C(48, 40, 62));
            fcircle((int)(H + d * 10).x, (int)(H + d * 10).y, 4, C(226, 190, 80));
            vector<V> bl;
            for (int i = 0; i <= 5; i++) bl.push_back(H + d * (11 + 10.0f * i) + nn * (sinf(i * 0.42f) * 3.0f));
            polyline(bl, 3, C(228, 235, 244));
            ln(bl[0], bl[5], 1, C(255, 255, 255));
        }
        hand(H);
    } else if (wi == W_SPEAR) {  // колющий выпад вперёд
        float ext;
        if (u < 0) ext = bob;
        else if (u < 0.3f) ext = -14 * outc(u / 0.3f);
        else if (u < 0.65f) ext = -14 + 60 * outc((u - 0.3f) / 0.35f);
        else ext = 46 * (1 - ease((u - 0.65f) / 0.35f));
        V A = P + f * (ext - 8) + n * 8, B = A + f * 74;
        ln(P + n * 6, A + f * 18, 5, skin);
        ln(A, B, 4, C(138, 98, 58));
        fpoly({B + f * 18, B + n * 5, B - f * 2, B - n * 5}, C(206, 214, 224));
        ln(B + f * 16, B, 1, C(255, 255, 255));
        ln(B - n * 4, B + n * 4, 3, C(110, 70, 40));
        if (u >= 0.3f && u < 0.7f)
            for (int j = 1; j <= 4; j++) {  // полосы скорости за остриём
                V q = B + f * 12 - f * (9.0f * j);
                ln(q + n * 4, q + n * 4 - f * 14, 1, C(255, 255, 255, 140 - j * 28));
                ln(q - n * 4, q - n * 4 - f * 14, 1, C(255, 255, 255, 140 - j * 28));
            }
        hand(A + f * 18);
    } else if (wi == W_CHAINSAW) {  // вибрация и бегущая цепь
        bool run = g.atk_t > 0 || g.swing > 0;
        V jit = run ? V(sinf(g.t * 95) * 1.8f, cosf(g.t * 83) * 1.8f) : V(0, 0);
        V B0 = P + f * 10 + n * 8 + jit, b1 = B0 + f * 8, b2 = B0 + f * 46;
        ln(B0 - f * 10, B0 + f * 8, 12, C(226, 120, 34));
        ln(B0 - f * 8 + n * 3, B0 - f * 2 + n * 3, 3, C(250, 190, 90));
        ln(b1, b2, 8, C(58, 62, 70));
        for (int i = 0; i < 9; i++) {  // зубья цепи бегут по шине
            float t = fmodf(i * 4.4f + g.t * (run ? 140.0f : 18.0f), 38.0f);
            V q = b1 + f * t;
            fcircle((int)(q + n * 4).x, (int)(q + n * 4).y, 1, C(220, 224, 230));
            fcircle((int)(q - n * 4).x, (int)(q - n * 4).y, 1, C(220, 224, 230));
        }
        fcircle((int)b2.x, (int)b2.y, 4, C(76, 82, 92));
        hand(B0 - f * 4 + n * 4);
    } else if (wi == W_BOW) {  // натяжение тетивы растёт с перезарядкой, после выстрела дрожит
        float pull = clampf(1.0f - g.cd / max(0.01f, w.cd), 0.0f, 1.0f) * (g.arrows > 0 ? 1.0f : 0.25f);
        float rel = (u >= 0 && u < 0.5f) ? 1 - u / 0.5f : 0.0f;
        V C0 = P + f * 20 + n * 2, top = C0 - n * 24 - f * (6 * pull), bot = C0 + n * 24 - f * (6 * pull);
        V nock = C0 - f * (3 + 17 * pull) + n * (sinf(g.t * 70) * 3 * rel);
        polyline({top, C0 - n * 13 + f * 5, C0 + f * 8, C0 + n * 13 + f * 5, bot}, 4, C(126, 88, 50));
        ln(top, nock, 1, C(240, 240, 230));
        ln(nock, bot, 1, C(240, 240, 230));
        if (g.arrows > 0 && rel == 0) {
            V tip = nock + f * 36;
            ln(nock, tip, 2, C(220, 200, 150));
            fpoly({tip + f * 7, tip + n * 3, tip - n * 3}, C(170, 176, 186));
            ln(nock + n * 3, nock + f * 6 + n * 1, 1, C(230, 80, 70));
            ln(nock - n * 3, nock + f * 6 - n * 1, 1, C(230, 80, 70));
        }
        ln(P + n * 6, C0, 5, skin);
        hand(C0);
        hand(nock);
    } else if (wi == W_XBOW) {  // арбалет: тетива оттягивается в ложе, плечи выгибаются
        float pull = clampf(1.0f - g.cd / max(0.01f, w.cd), 0.0f, 1.0f) * (g.arrows > 0 ? 1.0f : 0.25f);
        float rel = (u >= 0 && u < 0.5f) ? 1 - u / 0.5f : 0.0f;
        V S0 = P + f * 6 + n * 5, C0 = S0 + f * 24;
        ln(S0 - f * 8, S0 + f * 28, 6, C(122, 86, 50));
        V tl = C0 - n * 22 - f * (1 + 8 * pull), tr = C0 + n * 22 - f * (1 + 8 * pull);
        ln(C0, tl, 4, C(80, 60, 44));
        ln(C0, tr, 4, C(80, 60, 44));
        V nock = C0 - f * (2 + 18 * pull) + n * (sinf(g.t * 80) * 2.5f * rel);
        ln(tl, nock, 1, C(240, 240, 230));
        ln(nock, tr, 1, C(240, 240, 230));
        if (g.arrows > 0 && rel == 0) {
            V tip = nock + f * 26;
            ln(nock, tip, 2, C(210, 190, 140));
            fpoly({tip + f * 6, tip + n * 3, tip - n * 3}, C(170, 176, 186));
        }
        hand(S0 + f * 2);
    } else if (wi == W_PISTOL || wi == W_FLARE) {  // отдача, вспышка дула
        bool fl = wi == W_FLARE;
        float kick = (u >= 0 && u < 0.35f) ? (1 - u / 0.35f) * 7.0f : 0.0f;
        V gf = vrot(f, -kick * 1.4f * s), Hh = P + f * 12 + n * 7 - f * kick, tip = Hh + gf * (fl ? 18.0f : 20.0f);
        ln(Hh, tip, fl ? 9 : 6, fl ? C(204, 82, 42) : C(52, 54, 62));
        ln(Hh + n * 1, tip + n * 1, 2, fl ? C(250, 160, 110) : C(116, 120, 132));
        if (fl) ln(tip - gf * 2, tip, 11, C(236, 120, 60));
        fcircle((int)(Hh - gf * 2).x, (int)(Hh - gf * 2).y, 5, C(92, 62, 40));
        if (u >= 0 && u < 0.3f) {
            float k = u / 0.3f, R = (fl ? 24.0f : 16.0f) * (1 - k) + 4;
            flash(tip, R, fl ? C(255, 90, 40, 230) : C(255, 200, 80, 230), fl ? C(255, 220, 160) : C(255, 255, 230));
        }
        hand(Hh);
    } else if (wi == W_SLING) {  // рогатка: резинка оттягивается и хлопает
        float pull = clampf(1.0f - g.cd / max(0.01f, w.cd), 0.0f, 1.0f) * (g.acorns > 0 ? 1.0f : 0.2f);
        float rel = (u >= 0 && u < 0.5f) ? 1 - u / 0.5f : 0.0f;
        V F = P + f * 14 + n * 6;
        ln(P + n * 5, F, 4, wood);
        V pl = F + f * 9 - n * 8, pr = F + f * 9 + n * 8, pouch = F + f * (3 - 16 * pull) + n * (sinf(g.t * 75) * 2 * rel);
        ln(F, pl, 3, wood);
        ln(F, pr, 3, wood);
        ln(pl, pouch, 2, C(60, 40, 30));
        ln(pouch, pr, 2, C(60, 40, 30));
        if (g.acorns > 0 && rel == 0) fcircle((int)pouch.x, (int)pouch.y, 3, C(150, 100, 50));
        hand(F);
    } else if (wi == W_SPRAY) {  // баллончик с лаком; струя рисуется отдельно
        V B0 = P + f * 10 + n * 7;
        ln(B0 - f * 4, B0 + f * 8, 9, C(238, 142, 192));
        ln(B0 + f * 8, B0 + f * 12, 5, C(150, 155, 165));
        fcircle((int)(B0 + f * 13).x, (int)(B0 + f * 13).y, 2, C(60, 60, 70));
        if (g.swing > 0 && g.spray > 0)
            for (int i = 0; i < 5; i++) fcircle((int)(B0 + f * (16.0f + i * 6) + n * (sinf(g.t * 40 + i) * 2)).x, (int)(B0 + f * (16.0f + i * 6)).y, 2, C(255, 255, 255, 140));
        hand(B0 - f * 2);
    } else {  // кулаки: удары попеременно левой и правой
        float ext;
        if (u < 0) ext = 8 + bob;
        else if (u < 0.3f) ext = 8 - 6 * outc(u / 0.3f);
        else if (u < 0.65f) ext = 2 + 34 * outc((u - 0.3f) / 0.35f);
        else ext = 36 + (8 - 36) * ease((u - 0.65f) / 0.35f);
        V H1 = P + f * ext + n * (9 * s), H2 = P + f * 8 - n * (9 * s);
        ln(P + n * (7 * s), H1, 5, skin);
        ln(P - n * (7 * s), H2, 5, skin);
        fcircle((int)H1.x, (int)H1.y, 5, C(236, 208, 170));
        fcircle((int)H2.x, (int)H2.y, 5, C(236, 208, 170));
    }
    if (g.thr_t > 0) {  // бросок: рука уходит назад, потом выбрасывает молотов или взрывчатку
        float v = 1.0f - g.thr_t / max(0.01f, g.thr_dur);
        V back = P - f * 12 - n * 14, front = P + f * 28 + n * 4, from = P + n * 10 + f * 6, Hh;
        if (v < 0.5f) Hh = from + (back - from) * outc(v / 0.5f);
        else Hh = back + (front - back) * outc((v - 0.5f) / 0.5f);
        ln(P - n * 6, Hh, 5, skin);
        hand(Hh);
        if (v < 0.52f) {
            if (!g.thr_ex) {
                fcircle((int)Hh.x, (int)Hh.y, 6, C(150, 52, 40));
                fcircle((int)(Hh + f * 6).x, (int)(Hh + f * 6).y, 3, C(255, 176, 50));
            } else {
                ln(Hh - f * 4, Hh + f * 8, 6, C(200, 40, 40));
                fcircle((int)(Hh + f * 10).x, (int)(Hh + f * 10).y, 2, C(255, 235, 130));
            }
        } else if (v < 0.85f) {
            for (int j = 1; j <= 3; j++) ln(Hh - f * (6.0f * j) - n * 2, Hh - f * (6.0f * j + 8) - n * 2, 1, C(255, 255, 255, 150 - j * 40));
        }
    }
}
static void drawEntities(V cam, bool isNight) {
    int mode = g.mode;
    for (auto& dr : g.drops) {
        if (dr.mode != mode) continue;
        int dx = sx(dr.p, cam), dy = sy(dr.p, cam);
        if (dx > -40 && dx < W + 40 && dy > -40 && dy < H + 40) {
            if (dr.kind == D_ARMOR) {
                ocircle(dx, dy, 20, 2, C(60, 110, 190));
                const V shape[5] = {V(dx - 12, dy - 10), V(dx + 12, dy - 10), V(dx + 8, dy + 12), V(dx, dy + 17), V(dx - 8, dy + 12)};
                fpolyCore(shape, 5, C(140, 190, 255));
                opolyN(shape, 5, 2, C(60, 110, 190));
            } else if (dr.kind == D_STEALTH) {
                ocircle(dx, dy, 20, 2, C(40, 130, 60));
                const V shape[5] = {V(dx - 12, dy - 10), V(dx + 12, dy - 10), V(dx + 8, dy + 12), V(dx, dy + 17), V(dx - 8, dy + 12)};
                fpolyCore(shape, 5, C(80, 190, 95));
                opolyN(shape, 5, 2, C(40, 130, 60));
            } else if (dr.kind == D_SHELL) {
                ocircle(dx, dy, 18, 2, C(90, 150, 90));
                fellipse(dx - 14, dy - 10, 28, 20, C(70, 110, 55));
                fellipse(dx - 9, dy - 7, 18, 13, C(100, 145, 75));
                line(dx - 9, dy, dx + 9, dy, 1, C(55, 90, 45));
            } else {
                line(dx - 14, dy + 6, dx + 14, dy - 6, 3, C(200, 170, 110));
                line(dx - 14, dy - 2, dx + 14, dy - 14, 3, C(200, 170, 110));
                fpoly({V(dx + 14, dy - 6), V(dx + 6, dy - 9), V(dx + 8, dy - 1)}, C(220, 220, 230));
                fpoly({V(dx + 14, dy - 14), V(dx + 6, dy - 17), V(dx + 8, dy - 9)}, C(220, 220, 230));
            }
        }
    }
    for (auto& f : g.fx) {  // дымок, гильзы, искры
        int fx = sx(f.p, cam), fy = sy(f.p, cam);
        float k = f.t / max(0.01f, f.life);
        if (f.kind == 0) {
            int a = (int)(150 * (1 - k));
            fcircle(fx, fy, max(1, (int)(f.size * (0.6f + 1.2f * k))), f.var == 2 ? C(150, 210, 90, a) : (f.var ? C(236, 212, 200, a) : C(204, 204, 210, a)));
        } else if (f.kind == 1) {
            V d = vrot(V(1, 0), f.rot + k * 540.0f);
            float len = f.var ? 4.0f : 3.0f;
            line(fx - d.x * len, fy - d.y * len, fx + d.x * len, fy + d.y * len, f.var ? 4 : 3, f.var ? C(210, 60, 40) : C(216, 172, 62));
        } else {
            line(fx, fy, fx - f.v.x * 0.03f, fy - f.v.y * 0.03f, 2, C(255, 232, 130, (int)(255 * (1 - k))));
        }
    }
    for (auto& jt : g.jets) {  // огнемёт
        int fx = sx(jt.p, cam), fy = sy(jt.p, cam);
        float k = 1.0f - jt.t / 0.28f;
        fcircle(fx, fy, (int)(10 + 16 * k), C(225, 105, 20));
        fcircle(fx, fy, (int)(5 + 9 * k), C(255, 200, 70));
    }
    for (auto& fl : g.flames) {
        int fx = sx(fl.p, cam), fy = sy(fl.p, cam), fj = (int)(g.t * 10) % 3;
        fcircle(fx, fy, 66 + fj * 2, C(150, 50, 10));
        fcircle(fx, fy, 48 + fj * 2, C(225, 105, 20));
        fcircle(fx, fy, 26 + fj * 2, C(255, 190, 60));
    }
    drawBags(cam);
    drawWorldPickups(cam);
    vector<Ent*> en = curEn();
    for (Ent* e : en) drawEnemy(*e, cam);
    for (Ent* e : en)
        if (e->burn > 0) drawBurn(sx(e->p, cam), sy(e->p, cam), e->kind == K_BOSS ? 40 : (e->kind == K_MINI ? 30 : 22));
    for (auto& pr : g.proj) {
        int ax = sx(pr.p, cam), ay = sy(pr.p, cam);
        if (pr.molo) {
            fcircle(ax, ay, 9, C(90, 50, 20));
            fcircle(ax, ay - 5, 5, C(255, 150, 30));
        } else if (pr.expl) {
            fcircle(ax, ay, 10, C(60, 70, 50));
            fcircle(ax, ay - 4, 5, C(240, 210, 50));
        } else if (pr.flare) {
            fcircle(ax, ay, 14, C(255, 90, 40, 90));
            fcircle(ax, ay, 7, C(255, 160, 60));
            fcircle(ax, ay, 3, C(255, 245, 200));
        } else if (pr.acorn) {
            fcircle(ax, ay, 6, C(150, 100, 50));
            fcircle(ax, ay - 3, 4, C(100, 70, 35));
        } else if (vlen(pr.v) > 0) {
            V b = pr.p - vnorm(pr.v) * 14;
            line(ax, ay, sx(b, cam), sy(b, cam), 3, C(240, 240, 240));
        }
    }
    drawBlasts(cam);
    for (auto& ep : g.eproj) {
        int ex = sx(ep.p, cam), ey = sy(ep.p, cam);
        fcircle(ex, ey, 11, C(40, 90, 30));
        fcircle(ex, ey, 7, C(140, 235, 90));
    }
    int pcx = W / 2, pcy = H / 2;
    if (invisOn()) g_alpha = 90;  // невидимость: игрок полупрозрачный
    if (g.carry) {
        fcircle(pcx + 14, pcy - 12, 10, C(200, 120, 160));
        fcircle(pcx + 14, pcy - 26, 7, C(240, 200, 170));
    }
    if (g.climbing && mode >= 0) {  // скалолаз: цепляется за стену и тянется руками поочерёдно
        float sn = sinf(g.clm), sw = sinf(g.t * 2.2f) * 1.5f;
        int cx = pcx + (int)sw, cy = pcy;
        auto L2 = [&](float x1, float y1, float x2, float y2, int w, Col c) { line(cx + x1, cy + y1, cx + x2, cy + y2, w, c); };
        L2(-8, 10, -10 - 2 * sn, 26 - 7 * sn, 6, C(70, 70, 95));    // ноги упираются в стену
        L2(8, 10, 10 + 2 * sn, 26 + 7 * sn, 6, C(70, 70, 95));
        fellipse(cx - 10, cy - 12, 20, 28, C(110, 150, 120));       // тело, прижатое к стене
        L2(-8, -8, -15, -22 - 9 * sn, 5, C(240, 220, 180));         // руки: одна тянется вверх, другая подтягивает
        L2(8, -8, 15, -22 + 9 * sn, 5, C(240, 220, 180));
        float hx = sn > 0 ? -15 : 15, hy = -22 - 9 * fabsf(sn);     // альпинистский топор в поднятой руке
        L2(hx, hy + 4, hx, hy - 8, 3, C(120, 90, 60));
        L2(hx - 6, hy - 8, hx + 6, hy - 8, 4, C(190, 195, 205));
        fcircle(cx, cy - 20, 8, C(240, 220, 180));                  // голова повёрнута к стене
        fcircle(cx, cy - 23, 6, C(80, 55, 35));
        if (fabsf(sn) > 0.9f) fcircle(cx + (sn > 0 ? -14 : 14), cy - 30, 2, C(200, 190, 170));  // каменная крошка
    } else {
        fcircle(pcx, pcy, 14, C(240, 220, 180));
    }
    if (g.armor > 0) ocircle(pcx, pcy, 20, 3, C(110, 170, 255));
    if (g.stealth > 0) ocircle(pcx, pcy, 24, 2, C(70, 200, 90));
    if (!(g.climbing && mode >= 0)) fcircle((int)(pcx + g.face.x * 9), (int)(pcy + g.face.y * 9), 4, C(60, 40, 20));
    if (!(g.climbing && mode >= 0)) drawHeld(pcx, pcy);  // оружие в руке с анимацией
    g_alpha = 255;
    if (invisOn()) {  // стрелка направления движения / взгляда
        V d = g.face, nrm(-d.y, d.x), base(pcx + d.x * 34, pcy + d.y * 34), tip(pcx + d.x * 62, pcy + d.y * 62);
        line(base.x, base.y, tip.x, tip.y, 4, C(190, 140, 255));
        fpoly({tip, V(tip.x - d.x * 14 + nrm.x * 9, tip.y - d.y * 14 + nrm.y * 9), V(tip.x - d.x * 14 - nrm.x * 9, tip.y - d.y * 14 - nrm.y * 9)}, C(190, 140, 255));
    }

    // ночь (в пещерах тоже ночь, без тумана)
    float dk = mode == -1 ? max(darkK(), 0.78f * g.wx.storm) : 0.0f;  // закат/рассвет плавно; гроза темнит почти как ночь (чуть светлее)
    (void)isNight;
    if (mode == -1 && gfx >= 1 && dk > 0.01f) {
        float tw = twiK();
        if (tw > 0.01f) frect(-50, -50, W + 500, H + 500, C(255, 110, 40, (int)(46 * tw)));  // тёплый свет заката
        frect(-50, -50, W + 500, H + 500, C(0, 0, 30, (int)(130 * dk)));
        drawNightFog(cam, dk);
        drawStormFog(cam, g.wx.storm);
        if (g.fire > 0) {  // мягкий круг света костра: меньше огня — меньше круг
            int fr = (int)(50 + 1.2f * g.fire) + (((int)(g.t * 8) % 2) ? 4 : 0);
            int fx = sx(FIRE_P, cam), fy = sy(FIRE_P, cam);
            if (fx > -fr && fx < W + fr && fy > -fr && fy < H + fr) drawTorchLight(fx, fy - 6, fr, dk);
        }
        if (g.lighter) drawLighterGlow(pcx, pcy, dk, false);
        if (g.flashOn) drawFlashBeam(pcx, pcy, dk, false);
    } else if (isDarkMode(mode)) {
        frect(-50, -50, W + 500, H + 500, C(0, 0, 30, 150));
        if (GEO[mode].has && gfx >= 1) {
            int r = ((int)(g.t * 8) % 2) ? 132 : 124;
            for (auto& tq : g.caves[mode].torches) {
                int tx = sx(tq, cam), ty = sy(tq, cam);
                if (tx > -r && tx < W + r && ty > -r && ty < H + r) drawTorchLight(tx, ty - 12, r);
            }
        }
        if (g.lighter) drawLighterGlow(pcx, pcy, 1.0f, true);  // в пещере зажигалка даёт небольшой обзор
        if (g.flashOn) drawFlashBeam(pcx, pcy, 1.0f, true);     // фонарик светит конусом вперёд
    }
    if (mode == -1) drawWeather(cam);
    if (g.lighter && g.hp > 0) {  // огонёк зажигалки в руке
        int lfx = (int)(pcx + g.face.x * 16), lfy = (int)(pcy + g.face.y * 16 - 4);
        fcircle(lfx, lfy, 5, C(255, 150, 30));
        fcircle(lfx, lfy - 2, 3, C(255, 230, 120));
    }
}

// экран смерти: кровавые края, капли и красивый шрифт
static void drawDeathScreen() {
    float t = g.dead_t, a = clampf(t / 1.2f, 0.0f, 1.0f);
    frect(0, 0, W + 500, H + 500, C(25, 0, 0, (int)(150 * a)));
    int depth = (int)(min(W, H) * 0.14f * a);
    for (int i = 0; i < 14; i++) {  // слои у краёв: плотнее к самой кромке
        int th = depth * (14 - i) / 14;
        Col bc = C(150, 0, 0, (int)(26 * a));
        frect(0, 0, W, th, bc);
        frect(0, H - th, W, th, bc);
        frect(0, 0, th, H, bc);
        frect(W - th, 0, th, H, bc);
    }
    for (int i = 0; i < 26; i++) {  // капли крови стекают сверху
        unsigned h = (unsigned)(i * 2654435761u) >> 7;
        int x = (int)((i + 0.5f) * W / 26) + (int)(h % 30) - 15, w = 8 + (int)(h % 14);
        int len = (int)((30 + (h % 150)) * clampf((t - 0.2f - 0.04f * i) / 1.6f, 0.0f, 1.0f));
        if (len <= 0) continue;
        frect(x - w / 2, 0, w, len, C(140, 5, 5));
        fcircle(x, len, w * 2 / 3 + 1, C(170, 10, 10));
    }
    for (int i = 0; i < 12; i++) {  // и по бокам
        unsigned h = (unsigned)(i * 40503u + 977u) >> 3;
        int y = (int)((i + 0.5f) * H / 12) + (int)(h % 40) - 20, w = 8 + (int)(h % 10);
        int len = (int)((20 + (h % 90)) * clampf((t - 0.3f - 0.05f * i) / 1.6f, 0.0f, 1.0f));
        if (len <= 0) continue;
        frect(0, y - w / 2, len, w, C(130, 5, 5));
        frect(W - len, y - w / 2 + 6, len, w, C(130, 5, 5));
    }
    float ty = H * 0.38f;
    textC(fdead, T("dead"), C(30, 0, 0), W / 2.0f + 5, ty + 6);
    textC(fdead, T("dead"), C(215, 25, 25), W / 2.0f, ty);
    const char* dk = diff == DF_CORE ? "dead_core" : (diff == DF_HARD ? "dead_hard" : "dead_norm");
    int yy = (int)(ty + fdead.h * 0.9f);
    for (auto& ln : wrapText(fnorm, T(dk), W - 60)) {
        textC(fnorm, ln, C(255, 205, 205), W / 2.0f, (float)yy);
        yy += fnorm.h + 4;
    }
}

// ---------- журнал событий: полупрозрачный чат справа под кнопками ----------
static Rc chatRect() {
    int cw = min((int)(W * 0.4f), 560), x = W - cw - 10, y = PCy + PR + 20;
    return {x, y, cw, 7 * (fsmall.h + 4) + 16};
}
static V chatBtn() { return V(PCx - 9.6f * PR, (float)PCy); }  // кнопка показать / скрыть журнал
static void drawChat() {
    V b = chatBtn();
    int bx = (int)b.x, by = (int)b.y;
    fcircle(bx, by, PR, g.chatOn ? C(40, 70, 60) : C(60, 60, 60));
    ocircle(bx, by, PR, 3, g.chatOn ? C(150, 255, 180) : C(210, 210, 210));
    int bw = PR, bh = PR * 6 / 10;  // значок: речевой пузырь
    frect(bx - bw / 2, by - bh / 2 - 3, bw, bh, C(235, 240, 235));
    fpoly({V(bx - bw / 4.0f, by + bh / 2.0f - 3), V(bx - bw / 4.0f - 6, by + bh / 2.0f + 9), V(bx + 2.0f, by + bh / 2.0f - 3)}, C(235, 240, 235));
    for (int i = -1; i <= 1; i++) fcircle(bx + i * (PR / 5), by - 3, 3, C(50, 70, 60));
    if (g.chatNew && !g.chatOn) fcircle(bx + PR * 6 / 10, by - PR * 6 / 10, 7, C(255, 80, 60));
    if (!g.chatOn) return;
    Rc r = chatRect();
    frect(r.x, r.y, r.w, r.h, C(8, 14, 30, 110));
    orect(r.x, r.y, r.w, r.h, C(120, 150, 190, 150), 2);
    const int rows = 7;
    int lh = fsmall.h + 4, ww = r.w - 26;
    struct CL {
        string s;
        float age;
    };
    vector<CL> all;
    size_t from = g.log.size() > 40 ? g.log.size() - 40 : 0;
    for (size_t i = from; i < g.log.size(); i++)
        for (auto& ln : wrapText(fsmall, g.log[i].text, ww)) all.push_back({ln, g.t - g.log[i].t});
    if (all.empty()) all.push_back({T("chat_empty"), 99});
    int total = (int)all.size(), maxScroll = max(0, total - rows);
    g.chatScroll = clampf(g.chatScroll, 0.0f, (float)maxScroll);
    int start = max(0, total - rows - (int)(g.chatScroll + 0.5f));
    for (int k = 0; k < rows && start + k < total; k++) {
        const CL& c = all[start + k];
        Col col = c.age < 12 ? C(210, 255, 220) : (c.age < 45 ? C(170, 200, 180) : C(130, 150, 140));  // старые строки тускнеют
        text(fsmall, c.s, r.x + 10, r.y + 8 + k * lh, col);
    }
    if (start > 0) fpoly({V(r.x + r.w - 12.0f, r.y + 14.0f), V(r.x + r.w - 20.0f, r.y + 24.0f), V(r.x + r.w - 4.0f, r.y + 24.0f)}, C(200, 220, 255));
    if (g.chatScroll > 0.4f) fpoly({V(r.x + r.w - 12.0f, r.y + r.h - 14.0f), V(r.x + r.w - 20.0f, r.y + r.h - 24.0f), V(r.x + r.w - 4.0f, r.y + r.h - 24.0f)}, C(200, 220, 255));
}
static void drawUi(V cam, bool isNight, const JoyState& joy, const bool held[3], bool nearCon) {
    int mode = g.mode;
    const Weapon& w = WEAPONS[g.cur];
    int thrN = g.thr == 1 ? g.expl : g.molo;
    if (g.cold > 40) orect(0, 0, W, H, C(210, 235, 255), (int)(2 + 26 * (g.cold - 40) / 60));
    if (joy.on) {
        ocircle((int)joy.o.x, (int)joy.o.y, JR, 3, C(200, 200, 200));
        fcircle((int)joy.knob.x, (int)joy.knob.y, (int)(JR * 0.45f), C(150, 150, 150));
        ocircle((int)joy.knob.x, (int)joy.knob.y, (int)(JR * 0.45f), 3, C(230, 230, 230));
    } else {
        ocircle((int)PAD.x, (int)PAD.y, JR, 3, C(90, 90, 90));
        fcircle((int)PAD.x, (int)PAD.y, (int)(JR * 0.45f), C(70, 70, 70));
    }
    const char* names[3] = {"atk", "sw", "mo"};
    for (int i = 0; i < 3; i++) {
        Btn& b = BTN[i];
        Col col = held[i] ? C(130, 130, 130) : C(70, 70, 70);
        if (i == B_MO && thrN <= 0) col = C(55, 40, 40);
        fcircle((int)b.c.x, (int)b.c.y, (int)b.r, col);
        ocircle((int)b.c.x, (int)b.c.y, (int)b.r, 3, C(210, 210, 210));
        if (i == B_MO) {
            textC(fnorm, T(g.thr == 1 ? "ex" : "mo"), C(255, 230, 200), b.c.x, b.c.y - fnorm.h * 0.4f);
            textC(fnorm, fmt("x%d", thrN), C(255, 200, 80), b.c.x, b.c.y + fnorm.h * 0.6f);
        } else {
            textC(fnorm, T(names[i]), C(255, 255, 255), b.c.x, b.c.y);
        }
    }
    // кнопка паузы
    fcircle(PCx, PCy, PR, C(60, 60, 60));
    ocircle(PCx, PCy, PR, 3, C(210, 210, 210));
    frect(PCx - 12, PCy - 16, 9, 32, C(255, 255, 255));
    frect(PCx + 3, PCy - 16, 9, 32, C(255, 255, 255));
    V ib = invBtn();  // кнопка инвентаря (рюкзак)
    fcircle((int)ib.x, (int)ib.y, PR, C(60, 60, 60));
    ocircle((int)ib.x, (int)ib.y, PR, 3, C(210, 210, 210));
    frect((int)ib.x - 14, (int)ib.y - 10, 28, 26, C(200, 160, 90));
    frect((int)ib.x - 14, (int)ib.y - 10, 28, 9, C(150, 110, 55));
    orect((int)ib.x - 14, (int)ib.y - 10, 28, 26, C(60, 40, 20), 2);
    fcircle((int)ib.x, (int)ib.y - 14, 5, C(150, 110, 55));
    V lb = lighterBtn();  // кнопка зажигалки: вкл / выкл
    int lx = (int)lb.x, ly = (int)lb.y;
    fcircle(lx, ly, PR, g.lighter ? C(95, 70, 25) : C(60, 60, 60));
    ocircle(lx, ly, PR, 3, g.lighter ? C(255, 200, 80) : C(210, 210, 210));
    frect(lx - 9, ly - 2, 18, 20, C(170, 175, 185));
    frect(lx - 9, ly - 6, 18, 6, C(120, 125, 135));
    if (g.lighter) {
        fpoly({V((float)lx, (float)(ly - 28)), V((float)(lx - 7), (float)(ly - 10)), V((float)(lx + 7), (float)(ly - 10))}, C(255, 170, 40));
        fcircle(lx, ly - 11, 5, C(255, 225, 110));
    }
    if (g.flashlight) {  // кнопка фонарика: вкл / выкл
        V fb = flashBtn();
        int fbx = (int)fb.x, fby = (int)fb.y;
        fcircle(fbx, fby, PR, g.flashOn ? C(80, 78, 40) : C(60, 60, 60));
        ocircle(fbx, fby, PR, 3, g.flashOn ? C(255, 240, 140) : C(210, 210, 210));
        drawFlashlightIcon(fbx - PR / 8, fby + 2, PR * 3 / 5);
        if (g.flashOn)
            fpoly({V(fbx + PR * 0.55f, (float)fby), V(fbx + PR * 0.95f, fby - PR * 0.4f), V(fbx + PR * 0.95f, fby + PR * 0.4f)}, C(255, 240, 170, 130));
    }
    if (diff == DF_SECRET) {  // фиолетовая кнопка чит-меню
        Rc cb = cheatBtnRect();
        frect(cb.x, cb.y, cb.w, cb.h, g.cheat_open ? C(140, 80, 200) : C(88, 44, 140));
        orect(cb.x, cb.y, cb.w, cb.h, C(200, 140, 255), 3);
        textC(fnorm, T("cheat_btn"), C(245, 230, 255), cb.x + cb.w / 2.0f, cb.y + cb.h / 2.0f);
    }
    if (show_fps) text(fnorm, fmt("FPS %d", (int)g_fps), W - 190, PCy + PR + 10, C(255, 255, 120));

    frect(10, 10, 220, 20, C(80, 0, 0));
    frect(10, 10, (int)(220 * g.hp / 100), 20, C(220, 30, 30));
    frect(10, 34, 220, 12, C(25, 35, 55));
    frect(10, 34, (int)(220 * g.armor / 100), 12, C(100, 170, 240));
    if (g.stealth > 0) frect(10, 40, (int)(220 * g.stealth / 100), 6, C(60, 200, 80));  // зелёная скрытная броня
    orect(10, 34, 220, 12, C(190, 210, 235), 2);
    float vals[3] = {g.hunger, g.thirst, g.stam * 100 / STAM_MAX};
    Col scol[3] = {C(230, 150, 40), C(70, 150, 230), C(90, 210, 90)};
    if (g.adren > 0) scol[2] = C(255, 90, 60);  // адреналин: шкала выносливости горит красным
    for (int i = 0; i < 3; i++) {
        int bx0 = 10 + i * 76;
        frect(bx0 + 16, 52, 56, 12, C(30, 30, 36));
        frect(bx0 + 16, 52, (int)(56 * vals[i] / 100), 12, scol[i]);
        orect(bx0 + 16, 52, 56, 12, C(190, 200, 215), 2);
    }
    fcircle(18, 58, 7, C(230, 150, 40));
    frect(14, 55, 8, 3, C(240, 230, 200));
    fpoly({V(94, 49), V(87, 60), V(101, 60)}, C(70, 150, 230));
    fcircle(94, 61, 6, C(70, 150, 230));
    fpoly({V(172, 49), V(164, 60), V(170, 60), V(166, 69), V(177, 57), V(171, 57)}, C(255, 220, 60));
    if (g.cold > 1) {
        frect(10, 68, 220, 8, C(30, 40, 55));
        frect(10, 68, (int)(220 * g.cold / 100), 8, C(170, 220, 255));
        orect(10, 68, 220, 8, C(190, 210, 235), 2);
    }
    string place;
    if (mode == -1) place = onLand(g.p) ? string(T("island")) + " | " + (isNight ? T("night") : T("day")) + " " + to_string(dayNum()) : string(T("ocean"));
    else place = L(placeName(mode));
    string hud = fmt(T("hud"), (int)g.hp, g.wood, (int)g.fire, g.kills);
    string am;
    if (w.ammo == 1) am = string("  |  ") + T("arrows") + " " + to_string(g.arrows);
    else if (w.ammo == 2) am = string("  |  ") + T("bullets") + " " + to_string(g.bullets);
    else if (w.ammo == 3) am = string("  |  ") + T("acorns") + " " + to_string(g.acorns);
    else if (w.ammo == 4) am = string("  |  ") + T("it_flares") + " " + to_string(g.flares);
    else if (g.cur == W_SPRAY) am = string("  |  ") + fmt(T("spray_left"), g.spray);
    int fh = fnorm.h;
    text(fnorm, hud, 10, 84, C(255, 255, 255));
    text(fnorm, string(L(w.name)) + am + "  |  " + place, 10, 84 + fh, C(255, 255, 120));
    int yy2 = 84 + 2 * fh;
    string its;
    auto addIt = [&](const string& s) { its += (its.empty() ? "" : "  |  ") + s; };
    if (g.climb) addIt(T("it_climb"));
    if (g.scuba) addIt(T("it_scuba"));
    if (g.rocks > 0) addIt(fmt(T("it_rocks"), g.rocks));
    if (g.card) addIt(T("it_card"));
    if (g.gold) addIt(T("it_gold"));
    if (g.carry) addIt(T("it_girl"));
    if (!its.empty()) {
        text(fnorm, its, 10, yy2, C(190, 220, 255));
        yy2 += fh;
    }
    if (g.msg_t > 0 && !g.chatOn)  // пока журнал виден, сообщения показываются в нём
        for (auto& ln : wrapText(fnorm, g.msg, W - 40)) {
            text(fnorm, ln, 10, yy2 + 6, C(120, 255, 160));
            yy2 += fh;
        }
    drawChat();
    if (!g.sharks.empty()) textC(fbig, T("sharks"), C(255, 80, 80), W / 2.0f, H * 0.15f);
    if (mode == 5)
        for (auto& e : g.caves[5].en)
            if (e.kind == K_BOSS) {
                int bx = PCx - PR - 30 - 320;
                frect(bx, 10, 320, 18, C(60, 0, 0));
                frect(bx, 10, max(0, (int)(320 * e.hp / e.mx)), 18, C(230, 80, 20));
                text(fnorm, T("boss_name"), bx, 32, C(255, 255, 255));
            }
    if (nearCon) {
        textC(fnorm, T("only_one"), C(255, 255, 255), W / 2.0f, H * 0.25f);
        const Rc* rs[2] = {&RECT_PLANE, &RECT_TIMMY};
        const char* lk[2] = {"save_plane", "save_timmy"};
        Col cs[2] = {C(40, 90, 160), C(160, 90, 40)};
        for (int i = 0; i < 2; i++) {
            frect(rs[i]->x, rs[i]->y, rs[i]->w, rs[i]->h, cs[i]);
            orect(rs[i]->x, rs[i]->y, rs[i]->w, rs[i]->h, C(230, 230, 230), 4);
            textC(fnorm, T(lk[i]), C(255, 255, 255), rs[i]->x + rs[i]->w / 2.0f, rs[i]->y + rs[i]->h / 2.0f);
        }
    }
    if (hasNotes(mode))
        for (auto& nt : noteList(mode))
            if (vdist(g.p, nt.p) < 95) {
                if (g.note_open == nt.kind) drawNote(nt.kind);
                else textC(fbig, T("tap"), C(255, 240, 150), sx(nt.p, cam), sy(nt.p, cam) - 40);
                break;
            }
    if (g.hp <= 0) drawDeathScreen();
}

static void drawAll(V cam, bool isNight, const JoyState& joy, const bool held[3], bool nearCon) {
    if (g.mode == -1) drawOverworld(cam);
    else drawCave(cam);
    drawEntities(cam, isNight);
    drawUi(cam, isNight, joy, held, nearCon);
}


// ---------- кат-сцены (вступление и концовки) ----------
static float introT = -1;  // время вступительной сцены, -1 = её нет
static const float INTRO_GAME = 12.5f, INTRO_END = 16.0f, END_FINAL = 13.0f;
static const Pr SKIP_HINT = {"Коснись экрана, чтобы пропустить", "Tap to skip"};

static float cutS() { return min(W, H) / 1000.0f; }
static Col mixc(Col a, Col b, float k) {
    return C((int)(a.r + (b.r - a.r) * k), (int)(a.g + (b.g - a.g) * k), (int)(a.b + (b.b - a.b) * k));
}
static void cutSky(Col top, Col bot, float y1) {
    const int n = 28;
    for (int i = 0; i < n; i++) {
        int ya = (int)(y1 * i / n), yb = (int)(y1 * (i + 1) / n);
        frect(0, ya, W, yb - ya + 1, mixc(top, bot, i / (float)(n - 1)));
    }
}
static void cutFade(float a) {
    if (a <= 0.004f) return;
    frect(0, 0, W, H, C(0, 0, 0, (int)(min(a, 1.0f) * 255)));
}
static void cutHint() { textC(fsmall, L(SKIP_HINT), C(200, 200, 200), W / 2.0f, H * 0.965f); }
static void cutCloud(float x, float y, float s, Col c) {
    fellipse((int)(x - 60 * s), (int)(y - 14 * s), (int)(120 * s), (int)(36 * s), c);
    fellipse((int)(x - 30 * s), (int)(y - 32 * s), (int)(70 * s), (int)(36 * s), c);
    fellipse((int)(x + 10 * s), (int)(y - 24 * s), (int)(60 * s), (int)(32 * s), c);
}

// самолёт сбоку: ang > 0 — нос вниз, smoke > 0 — дым и огонь из двигателя
static void cutPlane(float x, float y, float s, float ang, float smoke, float t, bool gear) {
    float ca = cosf(ang), sa = sinf(ang);
    auto tf = [&](float px, float py) { return V(x + (px * ca - py * sa) * s, y + (px * sa + py * ca) * s); };
    auto dot = [&](V p, float r, Col c) { fcircle((int)p.x, (int)p.y, max(1, (int)(r * s)), c); };
    if (smoke > 0)
        for (int i = 14; i >= 1; i--) {
            V p = tf(-190.0f - i * 30, sinf(t * 3 + i) * 6);
            int gr = 70 + i * 6;
            fcircle((int)p.x, (int)p.y, max(1, (int)((10 + i * 3.2f) * s)), C(gr, gr, gr + 3, (int)(smoke * (210 - i * 12))));
        }
    fpoly({tf(-175, -16), tf(-220, -85), tf(-168, -85), tf(-105, -18)}, C(196, 202, 214));
    if (gear) {
        V a1 = tf(-40, 14), b1 = tf(-40, 30), a2 = tf(95, 14), b2 = tf(95, 30);
        line(a1.x, a1.y, b1.x, b1.y, max(2, (int)(5 * s)), C(90, 90, 96));
        line(a2.x, a2.y, b2.x, b2.y, max(2, (int)(5 * s)), C(90, 90, 96));
        dot(b1, 10, C(25, 25, 28));
        dot(b2, 10, C(25, 25, 28));
    }
    fpoly({tf(-175, -16), tf(110, -26), tf(195, -4), tf(195, 8), tf(110, 22), tf(-175, 14)}, C(238, 240, 245));
    V a = tf(-170, 3), b = tf(160, 4);
    line(a.x, a.y, b.x, b.y, max(2, (int)(6 * s)), C(40, 90, 170));
    for (int i = 0; i < 10; i++) dot(tf(-135.0f + i * 24, -8), 4.5f, C(70, 110, 165));
    dot(tf(165, -6), 6, C(60, 90, 130));
    fpoly({tf(-30, 8), tf(-95, 88), tf(-45, 88), tf(45, 10)}, C(176, 183, 196));
    dot(tf(-42, 62), 13, C(70, 72, 80));
    if (smoke > 0) {
        float fl = 0.8f + 0.4f * sinf(t * 31);
        for (int i = 0; i < 3; i++) dot(tf(-62.0f - i * 14, 62), (16 - i * 4) * fl, i == 0 ? C(255, 110, 20, 230) : C(255, 200, 60, 220));
    }
}

// человек спереди (face = false — силуэт со спины)
static void cutPerson(float x, float feet, float h, Col body, Col legs, Col hair, Col skin, bool face) {
    float hr = h * 0.085f, headY = feet - h + hr, top = headY + hr + h * 0.02f, th = h * 0.38f, tw = h * 0.26f;
    int legTop = (int)(top + th), fy = (int)feet;
    frect((int)(x - tw * 0.46f), legTop, (int)(tw * 0.42f), fy - legTop, legs);
    frect((int)(x + tw * 0.04f), legTop, (int)(tw * 0.42f), fy - legTop, legs);
    frect((int)(x - tw / 2 - h * 0.055f), (int)top + 2, (int)(h * 0.055f), (int)(th * 0.92f), body);
    frect((int)(x + tw / 2), (int)top + 2, (int)(h * 0.055f), (int)(th * 0.92f), body);
    frect((int)(x - tw / 2), (int)top, (int)tw, (int)th, body);
    fcircle((int)x, (int)headY, (int)hr, skin);
    fellipse((int)(x - hr * 1.05f), (int)(headY - hr * 1.08f), (int)(hr * 2.1f), (int)(hr * 1.15f), hair);
    if (face) {
        int er = max(1, (int)(hr * 0.1f));
        fcircle((int)(x - hr * 0.38f), (int)(headY + hr * 0.15f), er, C(30, 25, 25));
        fcircle((int)(x + hr * 0.38f), (int)(headY + hr * 0.15f), er, C(30, 25, 25));
        line(x - hr * 0.4f, headY + hr * 0.5f, x, headY + hr * 0.68f, 2, C(120, 50, 40));
        line(x, headY + hr * 0.68f, x + hr * 0.4f, headY + hr * 0.5f, 2, C(120, 50, 40));
    }
}

// ---- вступление: салон -> падение ----
static void cutCabin(float t) {
    float s = cutS();
    float k = t > 3.0f ? min(1.0f, t - 3.0f) : 0.0f;
    int ox = (int)(sinf(t * 47) * 7 * s * k), oy = (int)(cosf(t * 39) * 5 * s * k);
    frect(0, 0, W, H, C(46, 50, 62));
    frect(0, 0, W, (int)(H * 0.07f), C(70, 75, 88));
    for (int i = 0; i < 5; i++) fcircle((int)(W * (0.12f + i * 0.19f)), (int)(H * 0.035f), (int)(9 * s) + 1, C(255, 245, 200));
    int ww = (int)(460 * s), wh = (int)(560 * s), fr = (int)(26 * s);
    int wx = W / 2 - ww / 2 + ox, wy = (int)(H * 0.12f) + oy;
    frect(wx - fr, wy - fr, ww + 2 * fr, wh + 2 * fr, C(205, 208, 214));
    SDL_Rect cr = {wx, wy, ww, wh};
    SDL_RenderSetClipRect(ren, &cr);
    cutSky(C(60, 120, 215), C(190, 220, 250), (float)(wy + wh));
    for (int i = 0; i < 4; i++) {
        float span = ww + 300 * s;
        float cx = wx + ww + 150 * s - fmodf(t * (130 + i * 70) * s + i * 230 * s, span);
        cutCloud(cx, wy + (110 + i * 120) * s, 1.4f * s, C(255, 255, 255, 225));
    }
    if (t > 3.5f) {
        for (int i = 0; i < 6; i++) {
            float cx = wx + ww + 60 * s - fmodf(t * 520 * s + i * 110 * s, ww + 160 * s);
            float cy = wy + wh * 0.6f + sinf(i * 2.0f + t * 8) * 14 * s;
            fcircle((int)cx, (int)cy, (int)((30 + i * 7) * s), C(50, 50, 55, 210));
        }
        fcircle(wx + ww / 3, (int)(wy + wh * 0.6f), (int)((22 + 6 * sinf(t * 30)) * s), C(255, 130, 30, 230));
    }
    SDL_RenderSetClipRect(ren, nullptr);
    int bx = W / 2 + ox, fx = bx - (int)(130 * s), tx = bx + (int)(135 * s);
    int sw1 = (int)(250 * s), sw2 = (int)(210 * s);
    int t1 = wy + wh - (int)(110 * s), t2 = wy + wh - (int)(30 * s);
    Col seat = C(34, 52, 96), dark = C(22, 20, 28);
    fcircle(fx, t1 - (int)(70 * s), (int)(62 * s), dark);    // отец
    fcircle(tx, t2 - (int)(60 * s), (int)(44 * s), dark);    // Тимми
    frect(fx - sw1 / 2, t1, sw1, H - t1, seat);
    fellipse(fx - sw1 / 2, t1 - (int)(40 * s), sw1, (int)(80 * s), seat);
    frect(tx - sw2 / 2, t2, sw2, H - t2, seat);
    fellipse(tx - sw2 / 2, t2 - (int)(40 * s), sw2, (int)(80 * s), seat);
    if (t > 3.0f) frect(0, 0, W, H, C(255, 0, 0, (int)(70 * (0.5f + 0.5f * sinf(t * 10)))));
    if (t > 3.2f && fmodf(t * 8, 1.0f) < 0.3f) frect(0, 0, W, H, C(0, 0, 0, 140));
}
static void cutFall(float u) {
    float s = cutS(), hz = H * 0.62f;
    cutSky(C(24, 40, 100), C(250, 150, 90), hz);
    fcircle((int)(W * 0.22f), (int)(hz - 20 * s), (int)(70 * s), C(255, 220, 150, 230));
    for (int i = 0; i < 3; i++) cutCloud(W * (0.2f + i * 0.35f) - u * 20 * s, H * (0.1f + i * 0.08f), 1.5f * s, C(255, 190, 170, 140));
    frect(0, (int)hz, W, H - (int)hz + 1, C(18, 46, 88));
    for (int i = 0; i < 8; i++) frect((int)(W * 0.22f - (70 - i * 7) * s), (int)(hz + 8 * s + i * 16 * s), (int)((140 - i * 14) * s), max(2, (int)(5 * s)), C(255, 200, 130, 120));
    fpoly({V(W * 0.62f, hz + 2), V(W * 0.7f, hz - 70 * s), V(W * 0.76f, hz - 40 * s), V(W * 0.84f, hz - 120 * s), V(W * 0.95f, hz - 50 * s), V(W * 1.05f, hz + 2)}, C(14, 30, 34));
    float k = u / 5.0f;
    cutPlane(W * (0.18f + 0.45f * k), H * (0.16f + 0.40f * k * k), 0.85f * s, 0.08f + 0.85f * min(1.0f, u / 4.0f), 1.0f, u, false);
}
static void drawIntro(float t) {
    if (t < 5.0f) cutCabin(t);
    else cutFall(t - 5.0f);
    if (t > 9.7f && t < 10.1f) frect(0, 0, W, H, C(255, 255, 255, (int)(255 * (1 - (t - 9.7f) / 0.4f))));
    cutFade(1 - fabsf(t - 5.0f) / 0.3f);
    cutFade((t - 9.9f) / 0.6f);
    if (t < 9.0f) cutHint();
}

// ---- концовка «Спасти самолёт» ----
static void cutCity(float t) {
    float s = cutS(), hz = H * 0.78f;
    cutSky(C(30, 40, 95), C(245, 160, 110), hz);
    fcircle((int)(W * 0.8f), (int)(hz - 30 * s), (int)(80 * s), C(255, 210, 150, 220));
    cutCloud(W * 0.3f, H * 0.2f, 1.6f * s, C(255, 190, 170, 120));
    frect(0, (int)hz, W, H - (int)hz, C(18, 22, 40));
    for (int layer = 0; layer < 2; layer++) {
        float bw = (layer ? 100 : 64) * s, off = t * (layer ? 260 : 120) * s;
        int base = (int)(off / bw), n = (int)(W / bw) + 3;
        float sh = off - base * bw;
        for (int i = 0; i < n; i++) {
            int idx = base + i;
            float bh = ((idx * 37 + layer * 11) % 9 + 3) / 12.0f * (layer ? 0.34f : 0.24f) * H;
            int bx = (int)(i * bw - sh), by = (int)(hz - bh + (layer ? 30 * s : 0));
            frect(bx, by, (int)bw - 2, H - by, layer ? C(18, 22, 44) : C(40, 46, 82));
            if (layer)
                for (int ry = by + (int)(16 * s); ry < hz; ry += (int)(30 * s))
                    for (int c2 = 0; c2 < 2; c2++)
                        if ((idx * 7 + ry / 30 + c2 * 5) % 3) frect(bx + (int)((14 + c2 * 40) * s), ry, (int)(14 * s), (int)(16 * s), C(255, 215, 120, 210));
        }
    }
    cutPlane(W * 0.5f, H * 0.3f + sinf(t * 2) * 8 * s + t * 6 * s, 0.9f * s, 0.05f, 0, t, false);
}
static void cutAirport(float u) {
    float s = cutS(), hz = H * 0.56f, rt = hz + H * 0.05f, rb = H * 0.88f;
    cutSky(C(30, 40, 95), C(245, 160, 110), hz);
    fcircle((int)(W * 0.12f), (int)(hz - 20 * s), (int)(70 * s), C(255, 210, 150, 220));
    for (int i = 0; i * 48 * s < W; i++) {
        int bh = (int)(((i * 53) % 7 + 2) * 9 * s);
        frect((int)(i * 48 * s), (int)hz - bh, (int)(44 * s), bh + 2, C(46, 52, 92));
    }
    frect((int)(W * 0.06f), (int)(hz - 70 * s), (int)(W * 0.5f), (int)(70 * s) + 2, C(62, 66, 82));
    frect((int)(W * 0.06f + 10 * s), (int)(hz - 50 * s), (int)(W * 0.5f - 20 * s), (int)(22 * s), C(255, 205, 110, 230));
    int tx = (int)(W * 0.8f);
    frect(tx - (int)(14 * s), (int)(hz - 230 * s), (int)(28 * s), (int)(230 * s) + 2, C(78, 82, 96));
    frect(tx - (int)(46 * s), (int)(hz - 280 * s), (int)(92 * s), (int)(52 * s), C(70, 74, 88));
    frect(tx - (int)(40 * s), (int)(hz - 272 * s), (int)(80 * s), (int)(30 * s), C(160, 220, 240));
    frect(0, (int)hz, W, (int)(rt - hz) + 1, C(28, 56, 40));
    frect(0, (int)rt, W, (int)(rb - rt), C(52, 55, 62));
    frect(0, (int)rb, W, H - (int)rb, C(28, 56, 40));
    for (int i = 0; i * 70 * s < W; i++) {
        int lx = (int)(i * 70 * s + 20 * s), lr = max(2, (int)(4 * s));
        fcircle(lx, (int)(rt + 8 * s), lr, C(255, 220, 120));
        fcircle(lx, (int)(rb - 8 * s), lr, C(255, 255, 255));
    }
    for (int i = 0; i * 120 * s < W; i++) frect((int)(i * 120 * s), (int)((rt + rb) / 2), (int)(64 * s), max(2, (int)(6 * s)), C(235, 235, 235, 200));
    float s2 = 0.8f * s, gy = rt + (rb - rt) * 0.6f - 40 * s2, px, py, ang;
    if (u < 2.2f) {
        float k = u / 2.2f;
        px = W * (-0.12f + 0.42f * k);
        py = H * 0.2f + (gy - H * 0.2f) * k * k;
        ang = 0.12f - 0.17f * k;
    } else {
        float kk = min(1.0f, (u - 2.2f) / 4.3f);
        px = W * (0.30f + 0.34f * (1 - (1 - kk) * (1 - kk)));
        py = gy;
        ang = -0.05f * max(0.0f, 1 - (u - 2.2f) / 0.5f);
    }
    if (u > 2.2f && u < 3.8f)
        for (int j = 0; j < 6; j++)
            fcircle((int)(px - (40 + j * 28) * s2), (int)(gy + 30 * s2), (int)((8 + j * 6) * s2), C(230, 230, 235, (int)(max(0.0f, 160.0f - j * 22) * (1 - (u - 2.2f) / 1.6f))));
    cutPlane(px, py, s2, ang, 0, u, true);
}
static void cutGrave(float u) {
    (void)u;
    float sc = min((float)W, H * 0.62f) / 1000.0f, hz = H * 0.44f;
    cutSky(C(28, 32, 70), C(225, 140, 110), hz);
    fcircle((int)(W * 0.75f), (int)(hz - 10 * sc), (int)(60 * sc), C(255, 200, 140, 200));
    fpoly({V(0, hz), V(0, hz - 50 * sc), V(W * 0.3f, hz - 90 * sc), V(W * 0.6f, hz - 40 * sc), V(W * 0.85f, hz - 80 * sc), V((float)W, hz - 30 * sc), V((float)W, hz)}, C(40, 48, 70));
    frect(0, (int)hz, W, H - (int)hz, C(34, 58, 44));
    int gx = W / 2, gy = (int)(H * 0.52f);
    fellipse(gx - (int)(110 * sc), gy - (int)(18 * sc), (int)(220 * sc), (int)(40 * sc), C(0, 0, 0, 90));
    frect(gx - (int)(65 * sc), gy - (int)(190 * sc), (int)(130 * sc), (int)(190 * sc), C(150, 152, 158));
    fcircle(gx, gy - (int)(190 * sc), (int)(65 * sc), C(150, 152, 158));
    Col eng = C(105, 107, 114);
    line((float)gx, gy - 250 * sc, (float)gx, gy - 175 * sc, max(2, (int)(6 * sc)), eng);
    line(gx - 30 * sc, gy - 225 * sc, gx + 30 * sc, gy - 225 * sc, max(2, (int)(6 * sc)), eng);
    textC(fnorm, T("timmy"), C(70, 72, 80), (float)gx, gy - 110 * sc);
    fellipse(gx - (int)(110 * sc), gy - (int)(5 * sc), (int)(220 * sc), (int)(70 * sc), C(70, 52, 40));
    for (int i = 0; i < 7; i++) {
        Col fc = i % 3 == 0 ? C(220, 60, 60) : (i % 3 == 1 ? C(240, 210, 70) : C(240, 240, 240));
        fcircle((int)(gx - 90 * sc + i * 30 * sc), (int)(gy + 10 * sc + (i % 2) * 14 * sc), max(2, (int)(7 * sc)), fc);
    }
    Col sil = C(16, 18, 26);
    cutPerson(gx - 230 * sc, gy + 60 * sc, 300 * sc, sil, sil, sil, sil, false);
}
// ---- концовка «Спасти Тимми» ----
static void cutCrash(float t) {
    float s = cutS(), hz = H * 0.7f;
    cutSky(C(22, 28, 66), C(205, 115, 95), hz);
    for (int i = 0; i < 30; i++) fcircle((i * 397) % W, (i * 211) % (int)(H * 0.35f), 1 + (i % 3 == 0), C(255, 255, 255, 170));
    const float mx[7] = {0, 0.18f, 0.32f, 0.5f, 0.68f, 0.84f, 1.0f}, my[7] = {0.56f, 0.36f, 0.5f, 0.3f, 0.47f, 0.35f, 0.52f};
    vector<V> mt;
    mt.push_back(V(0, hz + 10));
    for (int i = 0; i < 7; i++) mt.push_back(V(W * mx[i], H * my[i]));
    mt.push_back(V((float)W, hz + 10));
    fpoly(mt, C(62, 72, 108));
    for (int i = 1; i < 6; i++) fpoly({V(W * mx[i], H * my[i]), V(W * mx[i] - 45 * s, H * my[i] + 75 * s), V(W * mx[i] + 45 * s, H * my[i] + 75 * s)}, C(225, 230, 245));
    if (t < 7.0f) {
        float k = t / 7.0f;
        cutPlane(W * (-0.12f + 0.74f * k), H * (0.12f + 0.52f * powf(k, 1.5f)), 0.8f * s, 0.12f + 0.7f * min(1.0f, t / 5.0f), 1.0f, t, false);
    }
    const float rx[6] = {0, 0.25f, 0.45f, 0.65f, 0.85f, 1.0f}, ry[6] = {0.74f, 0.64f, 0.72f, 0.61f, 0.69f, 0.63f};
    vector<V> rd;
    rd.push_back(V(0, (float)H));
    for (int i = 0; i < 6; i++) rd.push_back(V(W * rx[i], H * ry[i]));
    rd.push_back(V((float)W, (float)H));
    fpoly(rd, C(16, 20, 32));
    if (t > 7.0f) {
        float e = t - 7.0f;
        int cx = (int)(W * 0.62f), cy = (int)(H * 0.625f);
        fcircle(cx, cy, (int)((120 + e * 60) * s), C(255, 140, 40, (int)max(0.0f, 110.0f - e * 20)));
        if (e < 2.5f) fcircle(cx, cy, (int)((50 + 80 * min(e, 1.2f)) * s), C(255, 190, 60, (int)(220 * (1 - e / 2.5f))));
        if (e > 0.3f)
            for (int i = 0; i < 12; i++) {
                float rise = i * 38 * s * min(1.0f, e * 0.5f);
                fcircle((int)(cx + sinf(i * 1.7f + e * 2) * (14 + i * 3) * s), (int)(cy - rise), (int)((22 + i * 5) * s), C(40, 38, 42, 190 - i * 12));
            }
        if (e < 0.4f) frect(0, 0, W, H, C(255, 255, 255, (int)(255 * (1 - e / 0.4f))));
    }
}
static void cutFamily(float u) {
    float sc = min((float)W, H * 0.62f) / 1000.0f, hz = H * 0.46f;
    cutSky(C(110, 165, 235), C(255, 210, 150), hz);
    float pulse = 0.5f + 0.5f * sinf(u * 1.5f);
    int sy0 = (int)(hz - 30 * sc);
    fcircle(W / 2, sy0, (int)((190 + 10 * pulse) * sc), C(255, 230, 170, 60));
    fcircle(W / 2, sy0, (int)(120 * sc), C(255, 235, 180, 120));
    fcircle(W / 2, sy0, (int)(70 * sc), C(255, 248, 215));
    fpoly({V(0, hz), V(0, hz - 60 * sc), V(W * 0.25f, hz - 110 * sc), V(W * 0.5f, hz - 50 * sc), V(W * 0.78f, hz - 120 * sc), V((float)W, hz - 60 * sc), V((float)W, hz)}, C(70, 120, 90));
    frect(0, (int)hz, W, H - (int)hz, C(70, 130, 70));
    frect(0, (int)hz, W, (int)(40 * sc), C(95, 155, 85));
    float feet = H * 0.55f, fh = 340 * sc, th = 305 * sc, fx = W / 2.0f - 55 * sc, tx = W / 2.0f + 60 * sc;
    Col skin = C(228, 184, 154), pant = C(40, 42, 54);
    cutPerson(tx, feet, th, C(170, 70, 60), pant, C(95, 60, 35), skin, true);
    cutPerson(fx, feet, fh, C(50, 70, 110), pant, C(40, 32, 28), skin, true);
    float armY = feet - fh + fh * 0.2f;
    line(fx + fh * 0.1f, armY, tx + th * 0.1f, armY - th * 0.02f + (fh - th) * 0.5f, max(4, (int)(fh * 0.06f)), C(50, 70, 110));
}

static void drawEnding() {
    float t = g.end_t;
    int k = g.ending;
    if (t < END_FINAL) {
        if (k == 1) {
            if (t < 4.5f) cutCity(t);
            else cutAirport(t - 4.5f);
            cutFade(1 - fabsf(t - 4.5f) / 0.3f);
        } else {
            cutCrash(t);
        }
        cutFade((t - 10.4f) / 0.6f);
        if (t < 10.0f) cutHint();
        return;
    }
    float u = t - END_FINAL;
    frect(0, 0, W, H, C(0, 0, 0));
    if (k == 1) cutGrave(u);
    else cutFamily(u);
    cutFade(1 - u / 1.5f);
    if (u > 1.8f) {
        const Ending& en = ENDINGS[k];
        int py0 = (int)(H * 0.62f);
        frect(0, py0, W, H - py0, C(0, 0, 0, 175));
        textC(fbig, L(en.title), C(255, 220, 120), W / 2.0f, H * 0.68f);
        int ty = (int)(H * 0.74f);
        for (auto& ln : wrapText(fnorm, L(en.body), W - 60)) {
            textC(fnorm, ln, C(230, 230, 230), W / 2.0f, (float)ty);
            ty += fnorm.h + 6;
        }
        if (t > END_FINAL + 3.5f) textC(fnorm, T("again"), C(120, 255, 160), W / 2.0f, H * 0.955f);
    }
}
static void cutSounds(int kind, float a, float b) {
    auto at = [&](float x) { return a < x && b >= x; };
    if (kind == 3) {
        if (at(3.0f) || at(4.2f)) play(S_HURT);
        if (at(9.9f)) play(S_BOOM);
    } else if (kind == 1) {
        if (at(6.7f)) play(S_HIT);
    } else if (kind == 2) {
        if (at(7.0f)) play(S_BOOM);
    }
}


// ---------- достижения: названия, плашка-уведомление, экран списка ----------
static const Pr ACH_NAME[ACH_N] = {
    {"Самолёт в аэропорту", "Plane at the Airport"}, {"Тимми снова тут!", "Timmy Is Back!"},
    {"Боссоубийца", "Boss Slayer"}, {"Сама острота", "Sharp as a Blade"},
    {"Гроза лесов", "Terror of the Forests"}, {"Бессонная ночь", "Sleepless Night"},
    {"Эхо криков", "Echo of Screams"}, {"Эксперимент номер 32", "Experiment No. 32"},
    {"Не сбежишь!", "You Can't Escape!"}, {"Перевал Дятлова", "Dyatlov Pass"},
    {"Могучая сила", "Mighty Power"}, {"Одна жизнь", "One Life"},
    {"Чемпион!", "Champion!"}, {"Танк", "Tank"}, {"Сама милота", "Sweet Cuteness"},
    {"Зверь", "The Beast"}, {"Красота требует жертв!", "Beauty Requires Sacrifice!"},
    {"Невидимка", "Invisible"}, {"Только для богатых!", "Only for the Rich!"},
    {"Лесоруб", "Lumberjack"}, {"Серийный убийца", "Serial Killer"}, {"Коллекционер", "Collector"}};
static const Pr ACH_DESC[ACH_N] = {
    {"Многие жизни спасены, но на острове одна была потеряна.", "Lives were saved, but one was lost on the island."},
    {"Многие жизни были потеряны, но удалось спасти одного очень важного человека.", "Many lives were lost, but one precious soul was saved."},
    {"Победа над боссом в лаборатории.", "Defeat the boss in the laboratory."},
    {"Найди катану на карте.", "Find the katana on the map."},
    {"Найди бензопилу в одной из хижин.", "Find the chainsaw in one of the huts."},
    {"Переживи свою первую ночь.", "Survive your first night."},
    {"Полностью зачисти одну из пещер от врагов.", "Completely clear a whole cave."},
    {"Войди в лабораторию.", "Enter the laboratory."},
    {"Погибни от акул в океане.", "Die to sharks in the ocean."},
    {"Замёрзни насмерть в зимнем биоме.", "Freeze to death in the winter biome."},
    {"Открой секретный режим.", "Unlock the secret mode."},
    {"Пройди игру на хардкорной сложности.", "Win on hardcore difficulty."},
    {"Пройди игру менее чем за 5 минут.", "Win in under 5 minutes."},
    {"Заполни всю шкалу брони.", "Fill the entire armor bar."},
    {"Найди предмет от разработчика.", "Find the developer's item."},
    {"Зачисти все пещеры от врагов и забери оттуда всё оружие и все припасы.", "Clear every cave of enemies and take all the weapons and supplies from them."},
    {"Найди в пещере лак для волос.", "Find the hair spray in a cave."},
    {"Собери полный комплект скрытной брони.", "Collect a full set of stealth armor."},
    {"Найди яхту в море.", "Find the yacht at sea."},
    {"Собери 500 единиц древесины (за всё время).", "Collect 500 wood (cumulative over all time)."},
    {"Убей 250 существ (за всё время).", "Kill 250 creatures (cumulative)."},
    {"Собери все виды оружия, снарядов и предметов.", "Collect every kind of weapon, ammo and item."}};

static int toastId = -1;
static float toastT = 0;
static void updateToast(float dt) {
    if (toastId < 0 && !toastQ.empty()) {
        toastId = toastQ.front();
        toastQ.erase(toastQ.begin());
        toastT = 0;
        play(S_ACH);  // победный звук вместе с плашкой
    }
    if (toastId >= 0) {
        toastT += dt;
        if (toastT > 5.0f) toastId = -1;
    }
}
// мини-иконки достижений (фигурами SDL2); закрытые рисуются бледными
static void drawAchIcon(int id, int cx, int cy, int s, bool on, Col bg) {
    float f = (float)s;
    auto X = [&](float u) { return (int)(cx + f * u); };
    auto Y = [&](float v) { return (int)(cy + f * v); };
    auto P = [&](float u, float v) { return V(cx + f * u, cy + f * v); };
    int th = max(2, s / 8), sm = max(2, s / 7);
    g_alpha = on ? 255 : 90;
    switch (id) {
        case 0:  // самолёт в аэропорту
            frect(X(-1), Y(0.55f), (int)(2 * f), (int)(0.45f * f), C(70, 74, 84));
            for (int i = 0; i < 3; i++) frect(X(-0.8f + i * 0.6f), Y(0.74f), (int)(0.32f * f), max(2, s / 10), C(240, 240, 240));
            fellipse(X(-0.75f), Y(-0.25f), (int)(1.5f * f), (int)(0.5f * f), C(240, 242, 248));
            fpoly({P(-0.2f, -0.05f), P(-0.55f, 0.35f), P(-0.1f, 0.35f), P(0.3f, -0.05f)}, C(180, 190, 205));
            fpoly({P(-0.7f, -0.2f), P(-0.9f, -0.7f), P(-0.55f, -0.7f), P(-0.4f, -0.2f)}, C(190, 200, 215));
            line(X(-0.7f), Y(-0.02f), X(0.6f), Y(-0.02f), th, C(40, 90, 170));
            break;
        case 1:  // Тимми
            fcircle(X(0), Y(0.05f), (int)(0.7f * f), C(245, 205, 165));
            fellipse(X(-0.72f), Y(-0.75f), (int)(1.44f * f), (int)(0.8f * f), C(110, 70, 40));
            fcircle(X(-0.25f), Y(0.14f), sm, C(40, 30, 30));
            fcircle(X(0.25f), Y(0.14f), sm, C(40, 30, 30));
            line(X(-0.28f), Y(0.4f), X(0), Y(0.52f), th, C(150, 60, 50));
            line(X(0), Y(0.52f), X(0.28f), Y(0.4f), th, C(150, 60, 50));
            fcircle(X(0.72f), Y(-0.72f), max(2, s / 6), C(235, 60, 90));
            fcircle(X(0.9f), Y(-0.72f), max(2, s / 6), C(235, 60, 90));
            fpoly({P(0.62f, -0.66f), P(1.0f, -0.66f), P(0.81f, -0.38f)}, C(235, 60, 90));
            break;
        case 2:  // боссоубийца
            fpoly({P(-0.55f, -0.2f), P(-0.8f, -0.85f), P(-0.15f, -0.45f)}, C(225, 215, 190));
            fpoly({P(0.55f, -0.2f), P(0.8f, -0.85f), P(0.15f, -0.45f)}, C(225, 215, 190));
            fcircle(X(0), Y(0.1f), (int)(0.62f * f), C(130, 30, 80));
            fcircle(X(-0.25f), Y(0.02f), max(3, s / 6), C(255, 230, 60));
            fcircle(X(0.25f), Y(0.02f), max(3, s / 6), C(255, 230, 60));
            fpoly({P(-0.3f, 0.38f), P(-0.15f, 0.38f), P(-0.22f, 0.58f)}, C(250, 250, 250));
            fpoly({P(0.15f, 0.38f), P(0.3f, 0.38f), P(0.22f, 0.58f)}, C(250, 250, 250));
            line(X(0.9f), Y(-0.9f), X(-0.9f), Y(0.9f), th + 1, C(235, 240, 250));
            line(X(0.35f), Y(-0.35f), X(0.55f), Y(-0.55f) + 0, th + 2, C(220, 170, 50));
            break;
        case 3: drawWeaponIcon(W_KATANA, cx, cy, s); break;  // катана
        case 4:  // бензопила и дерево
            fpoly({P(-0.85f, 0.25f), P(-0.5f, -0.8f), P(-0.15f, 0.25f)}, C(40, 130, 60));
            frect(X(-0.55f), Y(0.25f), max(3, s / 4), (int)(0.4f * f), C(110, 75, 40));
            drawWeaponIcon(W_CHAINSAW, X(0.3f), Y(0.1f), (int)(0.8f * f));
            break;
        case 5:  // первая ночь: луна и звёзды
            fcircle(X(-0.1f), Y(0), (int)(0.75f * f), C(250, 235, 160));
            fcircle(X(0.2f), Y(-0.15f), (int)(0.65f * f), bg);
            fcircle(X(0.62f), Y(-0.6f), max(2, s / 9), C(255, 255, 255));
            fcircle(X(0.8f), Y(0.1f), max(2, s / 11), C(255, 255, 255));
            fcircle(X(0.45f), Y(0.62f), max(2, s / 10), C(255, 255, 255));
            break;
        case 6:  // эхо в пещере
            fpoly({P(-0.95f, 0.8f), P(-0.4f, -0.6f), P(0.1f, -0.9f), P(0.7f, -0.4f), P(0.95f, 0.8f)}, C(115, 108, 120));
            fellipse(X(-0.45f), Y(0.05f), (int)(0.9f * f), (int)(0.75f * f), C(15, 12, 20));
            ocircle(X(0), Y(0.4f), max(3, (int)(0.18f * f)), 2, C(255, 255, 255));
            ocircle(X(0), Y(0.4f), max(5, (int)(0.34f * f)), 2, C(210, 210, 220));
            break;
        case 7:  // эксперимент №32: колба
            fpoly({P(-0.2f, -0.9f), P(0.2f, -0.9f), P(0.2f, -0.3f), P(0.75f, 0.75f), P(-0.75f, 0.75f), P(-0.2f, -0.3f)}, C(195, 228, 238));
            fpoly({P(-0.42f, 0.15f), P(0.42f, 0.15f), P(0.72f, 0.7f), P(-0.72f, 0.7f)}, C(80, 230, 110));
            fcircle(X(-0.2f), Y(0.4f), max(2, s / 9), C(220, 255, 230));
            fcircle(X(0.25f), Y(0.3f), max(2, s / 11), C(220, 255, 230));
            if (s >= 26) textC(fsmall, "32", C(20, 70, 40), (float)X(0), (float)Y(0.5f));
            break;
        case 8:  // акула
            for (int i = 0; i < 3; i++) polyline({P(-0.95f + i * 0.1f, 0.62f + i * 0.12f), P(-0.45f + i * 0.1f, 0.5f + i * 0.12f), P(0.05f + i * 0.1f, 0.62f + i * 0.12f), P(0.55f + i * 0.1f, 0.5f + i * 0.12f), P(0.95f, 0.62f + i * 0.12f)}, max(2, s / 9), C(70, 140, 220));
            fpoly({P(-0.3f, 0.55f), P(0.0f, -0.85f), P(0.5f, 0.55f)}, C(125, 135, 155));
            fpoly({P(-0.9f, 0.55f), P(-0.7f, -0.1f), P(-0.45f, 0.55f)}, C(110, 120, 140));
            break;
        case 9:  // перевал Дятлова: палатка в снегу
            frect(X(-1), Y(0.45f), (int)(2 * f), (int)(0.55f * f), C(235, 240, 250));
            fpoly({P(-0.8f, 0.5f), P(-0.2f, -0.4f), P(0.4f, 0.5f)}, C(235, 130, 40));
            fpoly({P(-0.35f, 0.5f), P(-0.2f, 0.0f), P(-0.05f, 0.5f)}, C(60, 35, 20));
            for (int i = 0; i < 3; i++) {
                V d = vrot(V(1, 0), i * 60.0f);
                line(X(0.68f) - d.x * f * 0.3f, Y(-0.55f) - d.y * f * 0.3f, X(0.68f) + d.x * f * 0.3f, Y(-0.55f) + d.y * f * 0.3f, max(2, s / 10), C(200, 230, 255));
            }
            break;
        case 10:  // секретный режим: фиолетовый кристалл
            fpoly({P(0, -0.95f), P(0.75f, 0), P(0, 0.95f), P(-0.75f, 0)}, C(190, 120, 250));
            fpoly({P(0, -0.55f), P(0.33f, 0), P(0, 0.4f), P(-0.33f, 0)}, C(240, 210, 255));
            line(X(0.8f), Y(-0.8f), X(0.8f), Y(-0.45f), 2, C(255, 255, 255));
            line(X(0.62f), Y(-0.62f), X(0.98f), Y(-0.62f), 2, C(255, 255, 255));
            break;
        case 11:  // одна жизнь: сердце с единицей
            fcircle(X(-0.32f), Y(-0.25f), (int)(0.5f * f), C(225, 50, 70));
            fcircle(X(0.32f), Y(-0.25f), (int)(0.5f * f), C(225, 50, 70));
            fpoly({P(-0.8f, -0.1f), P(0.8f, -0.1f), P(0, 0.9f)}, C(225, 50, 70));
            textC(fsmall, "1", C(255, 255, 255), (float)X(0), (float)Y(-0.05f));
            break;
        case 12:  // чемпион: секундомер
            frect(X(-0.12f), Y(-0.95f), max(3, (int)(0.24f * f)), (int)(0.22f * f), C(210, 210, 220));
            fcircle(X(0), Y(0.12f), (int)(0.78f * f), C(235, 235, 245));
            fcircle(X(0), Y(0.12f), (int)(0.64f * f), C(40, 50, 75));
            line(X(0), Y(0.12f), X(0.32f), Y(-0.3f), th, C(255, 215, 70));
            for (int i = 0; i < 4; i++) {
                V d = vrot(V(1, 0), i * 90.0f);
                line(X(0) + d.x * f * 0.5f, Y(0.12f) + d.y * f * 0.5f, X(0) + d.x * f * 0.6f, Y(0.12f) + d.y * f * 0.6f, 2, C(220, 220, 230));
            }
            break;
        case 13:  // танк: щит
            fpoly({P(-0.75f, -0.8f), P(0.75f, -0.8f), P(0.75f, 0.1f), P(0, 0.95f), P(-0.75f, 0.1f)}, C(70, 110, 200));
            fpoly({P(-0.55f, -0.62f), P(0.55f, -0.62f), P(0.55f, 0.02f), P(0, 0.72f), P(-0.55f, 0.02f)}, C(120, 165, 245));
            line(X(0), Y(-0.55f), X(0), Y(0.55f), th, C(235, 240, 255));
            line(X(-0.4f), Y(-0.1f), X(0.4f), Y(-0.1f), th, C(235, 240, 255));
            break;
        case 14:  // милота: котик
            fpoly({P(-0.8f, -0.1f), P(-0.7f, -0.9f), P(-0.1f, -0.5f)}, C(245, 165, 60));
            fpoly({P(0.8f, -0.1f), P(0.7f, -0.9f), P(0.1f, -0.5f)}, C(245, 165, 60));
            fcircle(X(0), Y(0.1f), (int)(0.78f * f), C(245, 165, 60));
            fcircle(X(-0.28f), Y(0.02f), max(2, s / 8), C(50, 40, 35));
            fcircle(X(0.28f), Y(0.02f), max(2, s / 8), C(50, 40, 35));
            fpoly({P(-0.1f, 0.2f), P(0.1f, 0.2f), P(0, 0.34f)}, C(255, 150, 170));
            line(X(-0.95f), Y(0.2f), X(-0.45f), Y(0.28f), 2, C(60, 50, 45));
            line(X(0.95f), Y(0.2f), X(0.45f), Y(0.28f), 2, C(60, 50, 45));
            break;
        case 15:  // зверь: морда с клыками
            fpoly({P(-0.85f, -0.1f), P(-0.75f, -0.95f), P(-0.15f, -0.5f)}, C(70, 60, 58));
            fpoly({P(0.85f, -0.1f), P(0.75f, -0.95f), P(0.15f, -0.5f)}, C(70, 60, 58));
            fcircle(X(0), Y(0.1f), (int)(0.8f * f), C(105, 88, 75));
            fellipse(X(-0.5f), Y(-0.2f), (int)(0.35f * f), (int)(0.22f * f), C(235, 60, 40));
            fellipse(X(0.15f), Y(-0.2f), (int)(0.35f * f), (int)(0.22f * f), C(235, 60, 40));
            fcircle(X(0), Y(0.18f), max(2, (int)(0.14f * f)), C(30, 25, 25));
            fpoly({P(-0.4f, 0.4f), P(-0.15f, 0.4f), P(-0.28f, 0.78f)}, C(250, 250, 245));
            fpoly({P(0.15f, 0.4f), P(0.4f, 0.4f), P(0.28f, 0.78f)}, C(250, 250, 245));
            break;
        case 16:  // красота требует жертв: баллончик лака и искры
            drawWeaponIcon(W_SPRAY, X(-0.1f), Y(0.1f), (int)(0.95f * f));
            line(X(0.62f), Y(-0.9f), X(0.62f), Y(-0.4f), 2, C(255, 240, 150));
            line(X(0.37f), Y(-0.65f), X(0.87f), Y(-0.65f), 2, C(255, 240, 150));
            fcircle(X(0.85f), Y(0.35f), max(2, s / 9), C(255, 190, 230));
            break;
        case 17:  // невидимка: зелёный щит с зачёркнутым глазом
            fpoly({P(-0.75f, -0.8f), P(0.75f, -0.8f), P(0.75f, 0.1f), P(0, 0.95f), P(-0.75f, 0.1f)}, C(50, 140, 70));
            fpoly({P(-0.55f, -0.62f), P(0.55f, -0.62f), P(0.55f, 0.02f), P(0, 0.72f), P(-0.55f, 0.02f)}, C(95, 195, 115));
            fellipse(X(-0.4f), Y(-0.3f), (int)(0.8f * f), (int)(0.42f * f), C(240, 250, 240));
            fcircle(X(0), Y(-0.09f), max(2, (int)(0.15f * f)), C(30, 70, 40));
            line(X(-0.7f), Y(0.5f), X(0.7f), Y(-0.7f), th, C(235, 240, 255));
            break;
        case 18:  // только для богатых: яхта и золотая монета
            for (int i = 0; i < 2; i++)
                polyline({P(-0.95f, 0.7f + i * 0.2f), P(-0.45f, 0.58f + i * 0.2f), P(0.05f, 0.7f + i * 0.2f), P(0.55f, 0.58f + i * 0.2f), P(0.95f, 0.7f + i * 0.2f)}, max(2, s / 9), C(70, 140, 220));
            fpoly({P(-0.85f, 0.2f), P(0.85f, 0.2f), P(0.55f, 0.62f), P(-0.55f, 0.62f)}, C(245, 245, 250));
            line(X(0), Y(0.2f), X(0), Y(-0.85f), 2, C(110, 110, 120));
            fpoly({P(0.05f, -0.8f), P(0.05f, 0.1f), P(0.7f, 0.1f)}, C(250, 250, 255));
            fpoly({P(-0.05f, -0.5f), P(-0.05f, 0.1f), P(-0.6f, 0.1f)}, C(235, 235, 245));
            fcircle(X(0.62f), Y(-0.6f), (int)(0.32f * f), C(255, 200, 50));
            fcircle(X(0.62f), Y(-0.6f), (int)(0.22f * f), C(235, 165, 30));
            break;
        case 19:  // лесоруб: пень и топор
            frect(X(-0.85f), Y(0.3f), (int)(1.1f * f), (int)(0.6f * f), C(120, 82, 46));
            fellipse(X(-0.85f), Y(0.05f), (int)(1.1f * f), (int)(0.5f * f), C(205, 165, 105));
            fellipse(X(-0.65f), Y(0.17f), (int)(0.7f * f), (int)(0.26f * f), C(180, 135, 80));
            drawWeaponIcon(W_AXE, X(0.35f), Y(-0.1f), (int)(0.85f * f));
            break;
        case 20:  // серийный убийца: череп и кровавые чёрточки счёта
            fcircle(X(0), Y(-0.15f), (int)(0.72f * f), C(238, 236, 228));
            frect(X(-0.4f), Y(0.3f), (int)(0.8f * f), (int)(0.45f * f), C(238, 236, 228));
            fcircle(X(-0.28f), Y(-0.15f), (int)(0.2f * f), C(25, 20, 25));
            fcircle(X(0.28f), Y(-0.15f), (int)(0.2f * f), C(25, 20, 25));
            fpoly({P(-0.07f, 0.1f), P(0.07f, 0.1f), P(0, 0.25f)}, C(25, 20, 25));
            for (int i = 0; i < 3; i++) line(X(-0.24f + i * 0.24f), Y(0.5f), X(-0.24f + i * 0.24f), Y(0.75f), 1, C(90, 85, 80));
            for (int i = 0; i < 4; i++) line(X(-0.95f + i * 0.12f), Y(-0.95f), X(-0.95f + i * 0.12f), Y(-0.65f), 2, C(200, 30, 40));
            line(X(-1.0f), Y(-0.9f), X(-0.5f), Y(-0.7f), 2, C(200, 30, 40));
            break;
        case 21:  // коллекционер: сундук с самоцветами
            frect(X(-0.85f), Y(-0.05f), (int)(1.7f * f), (int)(0.9f * f), C(130, 85, 45));
            fpoly({P(-0.85f, -0.05f), P(-0.7f, -0.6f), P(0.7f, -0.6f), P(0.85f, -0.05f)}, C(165, 110, 55));
            line(X(-0.85f), Y(0.3f), X(0.85f), Y(0.3f), th, C(70, 45, 25));
            frect(X(-0.12f), Y(-0.12f), max(3, (int)(0.24f * f)), (int)(0.36f * f), C(250, 205, 60));
            fcircle(X(-0.4f), Y(-0.82f), max(2, (int)(0.16f * f)), C(235, 60, 80));
            fcircle(X(0), Y(-0.92f), max(2, (int)(0.16f * f)), C(80, 200, 240));
            fcircle(X(0.4f), Y(-0.82f), max(2, (int)(0.16f * f)), C(100, 220, 110));
            break;
        default: break;
    }
    g_alpha = 255;
}
// плашка сверху, как в Minecraft: плавно выезжает, держится и уезжает
static void drawToast() {
    if (toastId < 0) return;
    float u = toastT < 0.5f ? toastT / 0.5f : (toastT > 4.5f ? (5.0f - toastT) / 0.5f : 1.0f);
    float e = 1 - powf(1 - clampf(u, 0.0f, 1.0f), 3.0f);
    int pad = 14, ph = fsmall.h + fnorm.h + 2 * pad, is = ph - 2 * pad;
    string nm = L(ACH_NAME[toastId]);
    int pw = (int)min(W * 0.96f, (float)max(fnorm.h * 13, is + textW(fnorm, nm) + 4 * pad));
    int x = (W - pw) / 2, y = (int)(-ph - 10 + (ph + 22) * e);
    frect(x + 6, y + 8, pw, ph, C(0, 0, 0, 110));
    frect(x, y, pw, ph, C(40, 34, 30));
    frect(x, y, pw, 4, C(78, 66, 52));
    orect(x, y, pw, ph, C(220, 170, 50), 4);
    orect(x + 7, y + 7, pw - 14, ph - 14, C(120, 90, 30), 2);
    frect(x + pad, y + pad, is, is, C(72, 56, 30));
    orect(x + pad, y + pad, is, is, C(255, 205, 70), 3);
    drawAchIcon(toastId, x + pad + is / 2, y + pad + is / 2, (int)(is * 0.42f), true, C(72, 56, 30));
    text(fsmall, T("ach_got"), x + 2 * pad + is, y + pad - 2, C(255, 215, 90));
    text(fnorm, nm, x + 2 * pad + is, y + pad + fsmall.h - 2, C(245, 245, 245));
}

static float achScroll = 0;
struct AchLay {
    int m, top, bot, cardH, gap, iconS, tw;
    Rc back;
};
static AchLay achLay() {
    AchLay a;
    a.m = (int)(W * 0.04f);
    a.gap = 12;
    a.iconS = fbig.h * 3 / 2;
    a.tw = W - 2 * a.m - a.iconS - 50;
    a.top = a.m + fbig.h + fsmall.h + 12;
    int bh = max(fbig.h + 16, (int)(H * 0.075f));
    a.back = {W / 2 - (int)(W * 0.2f), H - bh - a.m / 2, (int)(W * 0.4f), bh};
    a.bot = a.back.y - a.m / 2;
    int ml = 1;
    for (int i = 0; i < ACH_N; i++) ml = max(ml, (int)wrapText(fsmall, L(ACH_DESC[i]), a.tw).size());
    a.cardH = max(a.iconS + 24, fnorm.h + ml * (fsmall.h + 2) + 26);
    return a;
}
static float achMaxScroll(const AchLay& a) { return max(0.0f, (float)(ACH_N * (a.cardH + a.gap) - (a.bot - a.top))); }
static void drawAchievements() {
    AchLay a = achLay();
    frect(0, 0, W + 500, H + 500, C(8, 14, 30));
    int cnt = 0;
    for (int i = 0; i < ACH_N; i++) cnt += ach[i] ? 1 : 0;
    textC(fbig, T("ach"), C(255, 215, 90), W / 2.0f, a.m + fbig.h * 0.5f);
    textC(fsmall, to_string(cnt) + " / " + to_string(ACH_N), C(170, 190, 200), W / 2.0f, a.m + fbig.h + fsmall.h * 0.5f + 4);
    SDL_Rect clip = {0, a.top, W, a.bot - a.top};
    SDL_RenderSetClipRect(ren, &clip);
    for (int i = 0; i < ACH_N; i++) {
        int y = a.top + i * (a.cardH + a.gap) - (int)achScroll;
        if (y > a.bot || y + a.cardH < a.top) continue;
        bool on = ach[i];
        int x = a.m, w = W - 2 * a.m, tx = x + a.iconS + 34;
        frect(x, y, w, a.cardH, on ? C(70, 58, 28) : C(26, 34, 46));
        orect(x, y, w, a.cardH, on ? C(255, 205, 70) : C(70, 85, 105), on ? 4 : 2);
        if (on) frect(x, y, 8, a.cardH, C(255, 205, 70));  // открытые подсвечиваются
        int iy = y + (a.cardH - a.iconS) / 2;
        frect(x + 16, iy, a.iconS, a.iconS, on ? C(100, 78, 30) : C(40, 48, 60));
        orect(x + 16, iy, a.iconS, a.iconS, on ? C(255, 205, 70) : C(70, 85, 105), 2);
        drawAchIcon(i, x + 16 + a.iconS / 2, iy + a.iconS / 2, (int)(a.iconS * 0.42f), on, on ? C(100, 78, 30) : C(40, 48, 60));
        text(fnorm, L(ACH_NAME[i]), tx, y + 10, on ? C(255, 235, 170) : C(150, 160, 170));
        string st = T(on ? "ach_open" : "ach_closed");
        text(fsmall, st, x + w - 14 - textW(fsmall, st), y + 12, on ? C(140, 235, 150) : C(180, 120, 120));
        int ty = y + 10 + fnorm.h + 2;
        for (auto& ln : wrapText(fsmall, L(ACH_DESC[i]), a.tw)) {
            text(fsmall, ln, tx, ty, on ? C(235, 225, 200) : C(125, 135, 150));
            ty += fsmall.h + 2;
        }
    }
    SDL_RenderSetClipRect(ren, nullptr);
    float ms = achMaxScroll(a);
    if (ms > 0) {  // полоса прокрутки
        int th = a.bot - a.top, bh2 = max(30, (int)(th * th / (th + ms)));
        frect(W - a.m / 2 - 3, a.top, 6, th, C(30, 40, 55));
        frect(W - a.m / 2 - 3, a.top + (int)((th - bh2) * achScroll / ms), 6, bh2, C(255, 205, 70));
    }
    frect(a.back.x, a.back.y, a.back.w, a.back.h, C(35, 70, 55));
    orect(a.back.x, a.back.y, a.back.w, a.back.h, C(150, 210, 170), 4);
    textC(fbig, T("back"), C(240, 245, 240), a.back.x + a.back.w / 2.0f, a.back.y + a.back.h / 2.0f);
}

// ---------- чит-меню (только на Секретной сложности) ----------
static int cheatTab = 0, cheatQty = 10;
static const Pr CHEAT_TABS[4] = {{"Режимы", "Modes"}, {"Статы", "Stats"}, {"Выдача", "Give"}, {"Спавн", "Spawn"}};
static const Pr CHEAT_TITLE = {"ЧИТ-МЕНЮ", "CHEAT MENU"};
static const Pr SPAWN_NAME[9] = {{"Абориген", "Native"}, {"Мутант", "Mutant"}, {"Мини-босс", "Mini-boss"}, {"Босс Experiment", "Boss Experiment"}, {"Заяц", "Rabbit"}, {"Олень", "Deer"}, {"Черепаха", "Turtle"}, {"Енот", "Raccoon"}, {"Акула", "Shark"}};
struct CBtn {
    int id;  // -1 подпись, -2 значение, 0..3 вкладки, 9 закрыть, 10..12 режимы, 20..28 статы, 30..34 количество, 100+ оружие, 120..122 снаряжение, 130..136 расходники, 200+ спавн
    Rc r;
    string label, sub;
    Col col;
    bool on;
};
static string f1(float v) {
    char b[24];
    snprintf(b, sizeof b, "%.1f", v);
    return b;
}
static vector<CBtn> cheatCtls() {
    vector<CBtn> v;
    int m = (int)(W * 0.03f), pad = 16, gap = 10, px = m + pad, pw = W - 2 * m - 2 * pad;
    int th = fnorm.h + 16, rh = fsmall.h + 24, y = m + fbig.h + 20;
    const Col pur = C(88, 44, 140), grn = C(50, 120, 70);
    int tw = (pw - 3 * gap) / 4;
    for (int i = 0; i < 4; i++) v.push_back({i, {px + i * (tw + gap), y, tw, th}, L(CHEAT_TABS[i]), "", cheatTab == i ? C(140, 80, 200) : pur, cheatTab == i});
    y += th + 16;
    auto lab = [&](const string& s) {
        v.push_back({-1, {px, y, pw, fsmall.h + 6}, s, "", C(200, 170, 255), false});
        y += fsmall.h + 10;
    };
    auto grid = [&](int id, int i, int cols, const string& s, Col c, bool on) {
        int cw = (pw - (cols - 1) * gap) / cols;
        v.push_back({id, {px + (i % cols) * (cw + gap), y + (i / cols) * (rh + gap), cw, rh}, s, "", c, on});
    };
    int c2 = W > H ? 3 : 2;
    if (cheatTab == 0) {
        const Pr tt[3] = {{"Режим Бога", "God mode"}, {"Невидимость", "Invisibility"}, {"Ноуклип (NoClip)", "NoClip"}};
        const Pr dd[3] = {{"Урон, голод, жажда и холод не отнимают HP", "Damage, hunger, thirst and cold do not drain HP"},
                          {"Враги вас не видят, животные не убегают", "Enemies cannot see you, animals do not flee"},
                          {"Проход сквозь стены, воду, камни и границы", "Walk through walls, water, rocks and borders"}};
        const bool st[3] = {g.c_god, g.c_inv, g.c_noclip};
        int ch = fnorm.h + fsmall.h + 24;
        for (int i = 0; i < 3; i++) {
            v.push_back({10 + i, {px, y, pw, ch}, L(tt[i]), L(dd[i]), st[i] ? grn : pur, st[i]});
            y += ch + gap;
        }
    } else if (cheatTab == 1) {
        const Pr nm[3] = {{"Скорость бега", "Run speed"}, {"Множитель урона", "Damage multiplier"}, {"Здоровье (HP)", "Health (HP)"}};
        const int val[3] = {g.c_speed, g.c_dmg, (int)g.hp};
        const string xs[3] = {"  (x" + f1(g.c_speed / 50.0f) + ")", "  (x" + f1(g.c_dmg / 10.0f) + ")", ""};
        for (int i = 0; i < 3; i++) {
            lab(string(L(nm[i])) + ": " + to_string(val[i]) + xs[i]);
            int bw = rh * 3 / 2;
            v.push_back({20 + i * 3, {px, y, bw, rh}, "-", "", pur, false});
            v.push_back({22 + i * 3, {px + bw + gap, y, pw - 2 * bw - 2 * gap, rh}, "", "", C(30, 24, 50), false});
            v.push_back({21 + i * 3, {px + pw - bw, y, bw, rh}, "+", "", pur, false});
            y += rh + gap + 14;
        }
    } else if (cheatTab == 2) {
        lab(W > H ? "Оружие" : "Оружие");
        for (int w = 0; w < 13; w++) grid(100 + w, w, c2, L(WEAPONS[w].name), hasWeapon(w) ? grn : pur, hasWeapon(w));
        y += ((13 + c2 - 1) / c2) * (rh + gap);
        lab("Снаряжение");
        grid(120, 0, 3, "Броня 100%", g.armor >= 99.5f ? grn : pur, g.armor >= 99.5f);
        grid(121, 1, 3, "Акваланг", g.scuba ? grn : pur, g.scuba);
        grid(122, 2, 3, "Альп. топор", g.climb ? grn : pur, g.climb);
        y += rh + gap;
        lab("Расходники: количество");
        grid(30, 0, 6, "-10", pur, false);
        grid(31, 1, 6, "-1", pur, false);
        grid(-2, 2, 6, to_string(cheatQty), C(30, 24, 50), false);
        grid(32, 3, 6, "+1", pur, false);
        grid(33, 4, 6, "+10", pur, false);
        grid(34, 5, 6, "999", pur, false);
        y += rh + gap;
        const Pr cn[7] = {{"Молотовы", "Molotovs"}, {"Взрывчатка", "Explosives"}, {"Стрелы", "Arrows"}, {"Патроны", "Bullets"}, {"Сигнальные патроны", "Flares"},
                            {"Желуди", "Acorns"}, {"Камни для ворот", "Gate stones"}};
        for (int i = 0; i < 7; i++) grid(130 + i, i, c2, string(L(cn[i])) + " +" + to_string(cheatQty), pur, false);
    } else {
        lab("Призвать рядом с игроком");
        for (int k = 0; k < 9; k++) grid(200 + k, k, c2, L(SPAWN_NAME[k]), pur, false);
    }
    v.push_back({9, {px + pw / 4, H - m - pad - th, pw / 2, th}, "ЗАКРЫТЬ", "", C(110, 40, 40), false});
    return v;
}
static void cheatSpawn(int k) {
    int mode = g.mode;
    V p = g.p + g.face * 90;
    if (!enemyOk(p)) p = g.p;
    vector<Ent>& lst = mode < 0 ? g.en : g.caves[mode].en;
    if (k <= 2) {
        Ent e = k == 0 ? mk(p, K_NATIVE) : (k == 1 ? mk(p, K_MUTANT, 0) : mkmini(p, 0));
        rescaleEnt(e);
        lst.push_back(e);
    } else if (k == 3) {
        if (mode < 0) {
            say("Босса можно призвать только в пещере");
            return;
        }
        Ent b;
        b.p = p;
        b.hp = b.mx = 650;
        b.kind = K_BOSS;
        b.cd = 3.0f;
        b.dir = V(0, 1);
        lst.push_back(b);
    } else if (k <= 7) {
        if (mode >= 0) {
            say("Животных можно призвать только на поверхности");
            return;
        }
        Ent a = newAnimal(k == 4 ? K_RABBIT : (k == 5 ? K_DEER : (k == 6 ? K_TURTLE : K_RACCOON)));
        a.p = p;
        g.an.push_back(a);
    } else {
        if (mode >= 0 || onLand(p)) {
            say("Акулу можно призвать только в океане");
            return;
        }
        Ent s;
        s.p = p;
        g.sharks.push_back(s);
    }
    say(string("Призвано: ") + L(SPAWN_NAME[k]));
}
static void cheatSetBar(int id, float px, const Rc& r) {
    int val = (int)clampf(roundf((px - r.x) / (float)r.w * 100.0f), 0.0f, 100.0f);
    g.cheated = true;
    if (id == 22) g.c_speed = val;
    else if (id == 25) g.c_dmg = val;
    else g.hp = (float)val;
}
static void cheatTap(V pos) {
    for (auto& b : cheatCtls()) {
        if (b.id == -1 || b.id == -2 || !inRc(pos.x, pos.y, b.r)) continue;
        int id = b.id;
        play(S_CLICK);
        if (id < 4) cheatTab = id;
        else if (id == 9) g.cheat_open = false;
        else {
            g.cheated = true;  // с читами достижения не выдаются
            if (id == 10) g.c_god = !g.c_god;
            else if (id == 11) g.c_inv = !g.c_inv;
            else if (id == 12) g.c_noclip = !g.c_noclip;
            else if (id == 20) g.c_speed = max(0, g.c_speed - 5);
            else if (id == 21) g.c_speed = min(100, g.c_speed + 5);
            else if (id == 23) g.c_dmg = max(0, g.c_dmg - 1);
            else if (id == 24) g.c_dmg = min(100, g.c_dmg + 1);
            else if (id == 26) g.hp = max(0.0f, g.hp - 5);
            else if (id == 27) g.hp = min(100.0f, g.hp + 5);
            else if (id == 22 || id == 25 || id == 28) cheatSetBar(id, pos.x, b.r);
            else if (id == 30) cheatQty = max(1, cheatQty - 10);
            else if (id == 31) cheatQty = max(1, cheatQty - 1);
            else if (id == 32) cheatQty = min(999, cheatQty + 1);
            else if (id == 33) cheatQty = min(999, cheatQty + 10);
            else if (id == 34) cheatQty = 999;
            else if (id >= 100 && id < 113) {
                if (!hasWeapon(id - 100)) g.owned.push_back(id - 100);
                if (id - 100 == W_SPRAY && g.spray <= 0) g.spray = 10.0f;
                g.cur = id - 100;
            } else if (id == 120) g.armor = 100;
            else if (id == 121) g.scuba = true;
            else if (id == 122) g.climb = true;
            else if (id == 130) g.molo += cheatQty;
            else if (id == 131) g.expl += cheatQty;
            else if (id == 132) g.arrows += cheatQty;
            else if (id == 133) g.bullets += cheatQty;
            else if (id == 134) g.flares += cheatQty;
            else if (id == 135) g.acorns += cheatQty;
            else if (id == 136) g.rocks += cheatQty;
            else if (id >= 200 && id < 209) cheatSpawn(id - 200);
        }
        return;
    }
}
static void cheatDrag(V pos) {  // ползунки: тянем палец по полосе
    for (auto& b : cheatCtls())
        if ((b.id == 22 || b.id == 25 || b.id == 28) && pos.x >= b.r.x && pos.x <= b.r.x + b.r.w && pos.y >= b.r.y - 10 && pos.y <= b.r.y + b.r.h + 10)
            cheatSetBar(b.id, pos.x, b.r);
}
static void drawCheatMenu() {
    int m = (int)(W * 0.03f);
    frect(0, 0, W + 500, H + 500, C(0, 0, 0, 170));
    frect(m, m, W - 2 * m, H - 2 * m, C(26, 18, 40));
    orect(m, m, W - 2 * m, H - 2 * m, C(200, 140, 255), 3);
    textC(fbig, L(CHEAT_TITLE), C(225, 190, 255), W / 2.0f, m + fbig.h * 0.8f);
    for (auto& b : cheatCtls()) {
        const Rc& r = b.r;
        if (b.id == -1) {
            text(fsmall, b.label, r.x, r.y, b.col);
            continue;
        }
        frect(r.x, r.y, r.w, r.h, b.col);
        orect(r.x, r.y, r.w, r.h, b.on ? C(255, 235, 120) : C(200, 140, 255), b.on ? 4 : 2);
        if (b.id == 22 || b.id == 25 || b.id == 28) {
            int val = b.id == 22 ? g.c_speed : (b.id == 25 ? g.c_dmg : (int)g.hp);
            frect(r.x + 3, r.y + 3, (r.w - 6) * val / 100, r.h - 6, C(170, 100, 235));
        } else if (b.id >= 10 && b.id <= 12) {
            text(fnorm, b.label, r.x + 16, r.y + 8, C(245, 235, 255));
            text(fsmall, b.sub, r.x + 16, r.y + 12 + fnorm.h, C(200, 185, 225));
            textC(fnorm, b.on ? "ВКЛ" : "ВЫКЛ", b.on ? C(150, 255, 160) : C(255, 140, 140), r.x + r.w - 60.0f, r.y + 8 + fnorm.h * 0.5f);
        } else {
            textC(b.id < 4 ? fnorm : fsmall, b.label, C(245, 235, 255), r.x + r.w / 2.0f, r.y + r.h / 2.0f);
        }
    }
}

// ---------- главный цикл ----------
static void showLoading() {
    SDL_SetRenderDrawColor(ren, 8, 14, 30, 255);
    SDL_RenderClear(ren);
    textC(fnorm, T("loading"), C(230, 230, 230), W / 2.0f, H / 2.0f);
    SDL_RenderPresent(ren);
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    SDL_SetHint("SDL_TOUCH_MOUSE_EVENTS", "0");
    SDL_SetHint("SDL_MOUSE_TOUCH_EVENTS", "0");
    SDL_SetHint("SDL_IOS_ORIENTATIONS", "Portrait PortraitUpsideDown LandscapeLeft LandscapeRight");  // работаем и в альбомном режиме
    if (SDL_Init(SDL_INIT_VIDEO) != 0) return 1;
    SDL_InitSubSystem(SDL_INIT_AUDIO);
    TTF_Init();
    win = SDL_CreateWindow("Forest", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 1080, 1920, SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_RESIZABLE | SDL_WINDOW_SHOWN);
    if (!win) return 2;
    ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) return 3;
    SDL_GetRendererOutputSize(ren, &W, &H);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    initFxTextures();  // диск, градиент света и конус фонарика создаются один раз
    initGeo();
    initRivers();
    initIsland();
    openFonts();
    LANG = CYR ? 0 : 1;
    loadSettings();
    loadProgress();  // достижения и факт прохождения
    applyLayout();
    showLoading();
    buildAudio();
    newGame();

    bool running = true, fingerMode = false;
    map<int, V> touches;
    JoyState joy;
    Uint32 last = SDL_GetTicks();
    long frameNo = 0;
    const int fpsCap[3] = {30, 40, 60};
    while (running) {
        Uint32 now = SDL_GetTicks();
        float dt = min((now - last) / 1000.0f, 0.05f);
        last = now;
        if (dt > 0) g_fps = g_fps * 0.9f + (1.0f / dt) * 0.1f;
        updateToast(dt);
        vector<pair<int, V>> downs;
        SDL_Event e;
        bool backKey = false;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                running = false;
            } else if (e.type == SDL_FINGERDOWN || e.type == SDL_FINGERMOTION) {
                fingerMode = true;
                touches.erase(-100);
                V pos(e.tfinger.x * W, e.tfinger.y * H);
                int id = (int)e.tfinger.fingerId;
                touches[id] = pos;
                if (e.type == SDL_FINGERDOWN) downs.push_back({id, pos});
            } else if (e.type == SDL_FINGERUP) {
                touches.erase((int)e.tfinger.fingerId);
            } else if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_AC_BACK || e.key.keysym.sym == SDLK_ESCAPE) backKey = true;
            } else if (!fingerMode) {
                if (e.type == SDL_MOUSEBUTTONDOWN) {
                    V pos((float)e.button.x, (float)e.button.y);
                    touches[-100] = pos;
                    downs.push_back({-100, pos});
                } else if (e.type == SDL_MOUSEMOTION && touches.count(-100)) {
                    touches[-100] = V((float)e.motion.x, (float)e.motion.y);
                } else if (e.type == SDL_MOUSEBUTTONUP) {
                    touches.erase(-100);
                }
            }
        }
        frameNo++;
        {  // размер экрана мог измениться (поворот, системная панель): подстраиваем шрифты и кнопки
            int nw = W, nh = H;
            SDL_GetRendererOutputSize(ren, &nw, &nh);
            if (nw > 0 && nh > 0 && (nw != W || nh != H)) {
                W = nw;
                H = nh;
                reopenFonts();
                applyLayout();
                touches.clear();
                joy.on = false;
            }
        }
        if (backKey) {
            if (state == 1 && g.cheat_open) {
                g.cheat_open = false;
            } else if (state == 1 && g.inv_open) {
                g.inv_open = false;
            } else if (state == 1) {
                state = 0;
                introT = -1;
                touches.clear();
                joy.on = false;
            } else if (state == 0) {
                running = false;
            } else {
                state = 0;
            }
        }
        updateMusic();
        bool skipDraw = false;
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);

        if (state == 0) {
            string act;
            for (auto& d : downs)
                for (auto& m : menuItems())
                    if (inRc(d.second.x, d.second.y, m.r)) act = m.key;
            if (!act.empty()) play(S_CLICK);
            if (act == "play" || act == "new") {
                state = 4;  // сначала выбор сложности
            } else if (act == "continue") {
                state = 1;
                touches.clear();
                joy.on = false;
            } else if (act == "howto") {
                state = 2;
                helpTab = 0;
                helpScroll = 0;
            } else if (act == "ach") {
                state = 5;
                achScroll = 0;
            } else if (act == "settings") {
                state = 3;
            } else if (act == "quit") {
                running = false;
            }
            if (state == 0) drawMenu();
            else if (state == 4) drawDiff();
            else if (state == 5) drawAchievements();
        } else if (state == 4) {
            string act;
            for (auto& d : downs)
                for (auto& m : diffItems())
                    if (inRc(d.second.x, d.second.y, m.r)) act = m.key;
            if (!act.empty()) play(S_CLICK);
            if (act == "back") {
                state = 0;
            } else if (act == "df4" && !beaten) {
                diffMsgUntil = SDL_GetTicks() + 2500;  // секретная закрыта: подсказка на кнопке
            } else if (act.size() == 3 && act[0] == 'd' && act[1] == 'f') {
                diff = act[2] - '0';
                newGame();
                introT = 0;  // вступительная кат-сцена
                started = true;
                state = 1;
                touches.clear();
                joy.on = false;
            }
            if (state == 4) drawDiff();
        } else if (state == 3) {
            string hitKey;
            float hitDx = 0;
            int hitW = 1;
            for (auto& d : downs)
                for (auto& m : settingsItems())
                    if (inRc(d.second.x, d.second.y, m.r)) {
                        hitKey = m.key;
                        hitDx = d.second.x - m.r.x;
                        hitW = m.r.w;
                    }
            if (!hitKey.empty()) {
                if (hitKey == "lang") LANG = 1 - LANG;
                else if (hitKey == "sound") sound_on = !sound_on;
                else if (hitKey == "music") {
                    if (hitDx > hitW * 2 / 3) music_vol = min(10, music_vol + 1);
                    else if (hitDx < hitW / 3) music_vol = max(0, music_vol - 1);
                } else if (hitKey == "sfx") {
                    if (hitDx > hitW * 2 / 3) sfx_vol = min(10, sfx_vol + 1);
                    else if (hitDx < hitW / 3) sfx_vol = max(0, sfx_vol - 1);
                } else if (hitKey == "gfx") gfx = (gfx + 1) % 3;
                else if (hitKey == "ui") {
                    ui_size = (ui_size + 1) % 3;
                    applyLayout();
                } else if (hitKey == "fps") show_fps = !show_fps;
                else if (hitKey == "back") state = 0;
                play(S_CLICK);
                saveSettings();
            }
            drawSettings();
        } else if (state == 2) {
            HelpLay hl = helpLay();
            for (auto& d : downs) {
                float tx = d.second.x, ty = d.second.y;
                if (inRc(tx, ty, hl.back)) {
                    state = 0;
                    play(S_CLICK);
                    break;
                } else if (inRc(tx, ty, hl.prev)) {
                    helpTab = (helpTab + HELP_TABS - 1) % HELP_TABS;
                    helpScroll = 0;
                    play(S_CLICK);
                } else if (inRc(tx, ty, hl.next)) {
                    helpTab = (helpTab + 1) % HELP_TABS;
                    helpScroll = 0;
                    play(S_CLICK);
                } else {
                    for (int i = 0; i < HELP_TABS; i++)
                        if (inRc(tx, ty, hl.tabs[i])) {
                            helpTab = i;
                            helpScroll = 0;
                            play(S_CLICK);
                        }
                }
            }
            static bool helpDrag = false;
            static float helpLastY = 0;
            if (!touches.empty() && inRc(touches.begin()->second.x, touches.begin()->second.y, hl.body)) {
                float ty = touches.begin()->second.y;
                if (helpDrag) helpScroll += helpLastY - ty;
                helpDrag = true;
                helpLastY = ty;
            } else helpDrag = false;
            drawHelp();
        } else if (state == 5) {  // список достижений: прокрутка пальцем
            AchLay al = achLay();
            for (auto& d : downs)
                if (inRc(d.second.x, d.second.y, al.back)) {
                    state = 0;
                    play(S_CLICK);
                }
            static bool achDrag = false;
            static float achLastY = 0;
            if (!touches.empty()) {
                float ty = touches.begin()->second.y;
                if (achDrag) achScroll += achLastY - ty;
                achDrag = true;
                achLastY = ty;
            } else achDrag = false;
            achScroll = clampf(achScroll, 0.0f, achMaxScroll(al));
            if (state == 5) drawAchievements();
        } else if (introT >= 0) {
            float pt = introT;
            introT += dt;
            cutSounds(3, pt, introT);
            if (!downs.empty()) {
                if (introT < INTRO_GAME) introT = INTRO_GAME;
                else introT = INTRO_END;
            }
            if (introT < INTRO_GAME) {
                drawIntro(introT);
            } else {
                bool nh[3] = {false, false, false};
                JoyState nj;
                drawAll(g.p - V(W / 2.0f, H / 2.0f), false, nj, nh, false);
                cutFade(1 - (introT - INTRO_GAME) / (INTRO_END - INTRO_GAME));
            }
            if (introT >= INTRO_END) {
                introT = -1;
                touches.clear();
                joy.on = false;
            }
        } else {
            int mode = g.mode;
            bool nearCon = mode == 6 && !g.ending && g.hp > 0 && vdist(g.p, CONSOLE_P) < 110;
            if (g.hp <= 0 && !g.ending) g.dead_t += dt;
            if (g.ending) {
                float pe = g.end_t;
                g.end_t += dt;
                cutSounds(g.ending, pe, g.end_t);
                if (g.end_t < END_FINAL && !downs.empty()) {
                    g.end_t = END_FINAL;  // тап пропускает ролик до финального кадра
                    downs.clear();
                }
            }
            if ((g.hp <= 0 || (g.ending && g.end_t > END_FINAL + 3.5f)) && !downs.empty()) {
                if (g.ending) {
                    newGame();
                } else if (diff == DF_CORE) {  // хардкор: после смерти только новая игра
                    state = 0;
                    started = false;
                } else {
                    respawn();
                }
                touches.clear();
                joy.on = false;
                skipDraw = true;
            } else if (g.cheat_open && g.hp > 0 && !g.ending) {  // чит-меню: игра на паузе
                for (auto& d : downs) cheatTap(d.second);
                for (auto& t : touches) cheatDrag(t.second);
                bool nh[3] = {false, false, false};
                JoyState nj;
                drawAll(g.p - V(W / 2.0f, H / 2.0f), mode == -1 && fmodf(g.day, 60.0f) > 30, nj, nh, false);
                if (g.cheat_open) drawCheatMenu();
                else {
                    touches.clear();
                    joy.on = false;
                }
            } else if (g.inv_open && g.hp > 0 && !g.ending) {  // окно инвентаря: игра на паузе
                for (auto& d : downs) invTap(d.second);
                bool nh[3] = {false, false, false};
                JoyState nj;
                drawAll(g.p - V(W / 2.0f, H / 2.0f), mode == -1 && fmodf(g.day, 60.0f) > 30, nj, nh, false);
                if (g.inv_open) drawInventory();
                touches.clear();
                joy.on = false;
            } else {
                bool goMenu = false;
                for (auto& d : downs) {
                    V pos = d.second;
                    if (vdist(pos, V((float)PCx, (float)PCy)) < PR + 15) {
                        goMenu = true;
                        break;
                    }
                    if (diff == DF_SECRET && inRc(pos.x, pos.y, cheatBtnRect())) {
                        g.cheat_open = true;
                        touches.clear();
                        joy.on = false;
                        break;
                    }
                    if (vdist(pos, invBtn()) < PR + 15) {
                        g.inv_open = true;
                        touches.clear();
                        joy.on = false;
                        break;
                    }
                    if (vdist(pos, lighterBtn()) < PR + 15) {
                        g.lighter = !g.lighter;
                        play(S_CLICK);
                        continue;
                    }
                    if (g.flashlight && vdist(pos, flashBtn()) < PR + 15) {
                        g.flashOn = !g.flashOn;
                        play(S_CLICK);
                        continue;
                    }
                    if (vdist(pos, chatBtn()) < PR + 15) {  // показать / скрыть журнал событий
                        g.chatOn = !g.chatOn;
                        if (g.chatOn) g.chatNew = false;
                        play(S_CLICK);
                        continue;
                    }
                    if (g.note_open >= 0) {
                        g.note_open = -1;
                        continue;
                    }
                    if (hasNotes(mode)) {
                        bool tapped = false;
                        for (auto& nt : noteList(mode)) {
                            V nsp = nt.p - g.p + V(W / 2.0f, H / 2.0f);
                            if (vdist(g.p, nt.p) < 95 && vdist(pos, nsp) < 90) {
                                g.note_open = nt.kind;
                                if (nt.kind == NT_CAT) achUnlock(14);  // Сама милота: первый просмотр рисунка
                                tapped = true;
                                break;
                            }
                        }
                        if (tapped) continue;
                    }
                    if (nearCon) {
                        if (inRc(pos.x, pos.y, RECT_PLANE)) {
                            g.ending = 1;
                            g.end_t = 0;
                            onGameWon(1);
                            continue;
                        }
                        if (inRc(pos.x, pos.y, RECT_TIMMY)) {
                            g.ending = 2;
                            g.end_t = 0;
                            onGameWon(2);
                            continue;
                        }
                    }
                    int b = uiHit(pos);
                    if (b == B_SW) {
                        size_t i = find(g.owned.begin(), g.owned.end(), g.cur) - g.owned.begin();
                        g.cur = g.owned[(i + 1) % g.owned.size()];
                        say(fmt(T("weapon"), L(WEAPONS[g.cur].name)));
                        play(S_CLICK);
                    } else if (b == B_MO) {
                        throwMolo();
                    } else if (b == B_NONE && !joy.on && pos.x < W * 0.6f) {
                        joy.on = true;
                        joy.id = d.first;
                        joy.o = pos;
                    }
                }
                if (goMenu) {
                    g.inv_open = false;
                    g.cheat_open = false;
                    state = 0;
                    touches.clear();
                    joy.on = false;
                    skipDraw = true;
                } else {
                    {  // пролистывание журнала пальцем
                        static bool chatDrag = false;
                        static float chatLastY = 0;
                        bool inside = false;
                        float ty = 0;
                        if (g.chatOn)
                            for (auto& t : touches)
                                if (!(joy.on && t.first == joy.id) && inRc(t.second.x, t.second.y, chatRect())) {
                                    inside = true;
                                    ty = t.second.y;
                                    break;
                                }
                        if (inside) {
                            if (chatDrag) g.chatScroll += (ty - chatLastY) / (fsmall.h + 4);
                            chatDrag = true;
                            chatLastY = ty;
                        } else chatDrag = false;
                    }
                    V mv(0, 0);
                    if (joy.on) {
                        auto it = touches.find(joy.id);
                        if (it != touches.end()) {
                            V dv = it->second - joy.o;
                            float Ld = vlen(dv);
                            if (Ld > JR) {
                                joy.o = joy.o + vnorm(dv) * (Ld - JR);
                                dv = it->second - joy.o;
                                Ld = vlen(dv);
                            }
                            if (Ld > JR * 0.12f) mv = vnorm(dv) * min(1.0f, Ld / JR);
                            joy.knob = joy.o + dv;
                        } else {
                            joy.on = false;
                        }
                    }
                    bool held[3] = {false, false, false}, atk = false;
                    for (auto& t : touches) {
                        if (joy.on && t.first == joy.id) continue;
                        int b = uiHit(t.second);
                        if (b != B_NONE) {
                            held[b] = true;
                            if (b == B_ATK) atk = true;
                        }
                    }
                    if (g.hp > 0 && !g.ending)
                        if (updateGame(dt, mv, atk)) skipDraw = true;
                    if (!skipDraw) {
                        V cam = g.p - V(W / 2.0f, H / 2.0f);
                        bool isNight = fmodf(g.day, 60.0f) > 30;
                        if (g.ending) drawEnding();
                        else drawAll(cam, isNight, joy, held, nearCon);
                    }
                }
            }
        }
        if (!skipDraw) {
            drawToast();  // плашка достижения поверх любого экрана
            SDL_RenderPresent(ren);
        }
        Uint32 el = SDL_GetTicks() - now;
        int target = 1000 / fpsCap[gfx];
        if ((int)el < target) SDL_Delay(target - el);
    }
    freeFxTextures();
    for (auto& e : texCache) SDL_DestroyTexture(e.second.t);
    if (adev) SDL_CloseAudioDevice(adev);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    saveProgress();
    TTF_Quit();
    SDL_Quit();
    return 0;
}
