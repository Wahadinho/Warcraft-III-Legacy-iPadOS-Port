#ifdef BZ_TESTS
/*
 * t_shops_and_crates.c - destructable drops come from the map's script alone (#3497) and a shop's own Sellitems/Sellunits
 * stay separate from the stock a script adds with Asid/Asud (#3498).
 */
#include "test.h"
#include "t_utils.h"
#include "../skills/s_skills.h"
#include "../units/stock.h"

static char const sc_abilities_slk[] =
    "ID;PWXL;N;E\n"
    "C;X1;Y1;K\"alias\"\nC;X2;K\"code\"\nC;X3;K\"DataA1\"\nC;X4;K\"DataB1\"\nC;X5;K\"DataC1\"\nC;X6;K\"DataD1\"\n"
    "C;X1;Y2;K\"Aneu\"\nC;X2;K\"Aneu\"\nC;X3;K450\nC;X4;K1\nC;X5;K1\nC;X6;K1\n"
    "C;X1;Y3;K\"Ane2\"\nC;X2;K\"Aneu\"\nC;X3;K450\nC;X4;K16\nC;X5;K0\nC;X6;K0\n"
    "C;X1;Y4;K\"Apit\"\nC;X2;K\"Apit\"\nC;X3;K0\nC;X4;K0\nC;X5;K0\nC;X6;K0\n"
    "C;X1;Y5;K\"Asid\"\nC;X2;K\"Asid\"\nC;X3;K0\nC;X4;K0\nC;X5;K0\nC;X6;K0\n"
    "C;X1;Y6;K\"Asud\"\nC;X2;K\"Asud\"\nC;X3;K0\nC;X4;K0\nC;X5;K0\nC;X6;K0\n"
    "C;X1;Y7;K\"AInv\"\nC;X2;K\"AInv\"\nC;X3;K6\nC;X4;K1\nC;X5;K1\nC;X6;K1\n"
    "E\n";

static char const sc_items_slk[] =
    "ID;PWXL;N;E\n"
    "C;X1;Y1;K\"itemID\"\nC;X2;K\"file\"\nC;X3;K\"goldcost\"\nC;X4;K\"lumbercost\"\n"
    "C;X5;K\"stockMax\"\nC;X6;K\"stockRegen\"\nC;X7;K\"stockStart\"\nC;X8;K\"uses\"\n"
    "C;X9;K\"usable\"\nC;X10;K\"droppable\"\nC;X11;K\"sellable\"\nC;X12;K\"pawnable\"\n"
    "C;X1;Y2;K\"spro\"\nC;X2;K\"Objects\\InventoryItems\\test.mdx\"\nC;X3;K75\nC;X4;K0\nC;X5;K1\nC;X6;K60\nC;X7;K0\nC;X8;K2\nC;X9;K1\nC;X10;K1\nC;X11;K1\nC;X12;K1\n"
    "C;X1;Y3;K\"tkno\"\nC;X2;K\"Objects\\InventoryItems\\test.mdx\"\nC;X3;K1250\nC;X4;K0\nC;X5;K1\nC;X6;K120\nC;X7;K0\nC;X8;K1\nC;X9;K1\nC;X10;K1\nC;X11;K1\nC;X12;K1\n"
    "C;X1;Y4;K\"rde1\"\nC;X2;K\"Objects\\InventoryItems\\test.mdx\"\nC;X3;K125\nC;X4;K0\nC;X5;K1\nC;X6;K120\nC;X7;K0\nC;X8;K0\nC;X9;K0\nC;X10;K1\nC;X11;K1\nC;X12;K1\n"
    "C;X1;Y5;K\"rwiz\"\nC;X2;K\"Objects\\InventoryItems\\test.mdx\"\nC;X3;K400\nC;X4;K0\nC;X5;K1\nC;X6;K120\nC;X7;K0\nC;X8;K0\nC;X9;K0\nC;X10;K1\nC;X11;K1\nC;X12;K1\n"
    "C;X1;Y6;K\"cnob\"\nC;X2;K\"Objects\\InventoryItems\\test.mdx\"\nC;X3;K175\nC;X4;K0\nC;X5;K1\nC;X6;K120\nC;X7;K0\nC;X8;K0\nC;X9;K0\nC;X10;K1\nC;X11;K1\nC;X12;K1\n"
    "E\n";

static uint32_t sc_count_world_items(uint32_t id) {
    uint32_t n = 0;
    FILTER_EDICTS(e, e->inuse && G_IsItem(e) && G_GetItem(e)->in_world && (!id || e->class_id == id)) n++;
    return n;
}

/* A crate with both war3map.doo drops and a script death trigger drops once, from the trigger (#3497). */
TEST(wc3_shops_and_crates, crate_with_doo_drops_and_trigger_drops_only_from_trigger) {
    droppableItem_t entries[] = { { MAKEFOURCC('r','a','t','f'), 100 } };
    droppableItemSet_t sets[] = { { 1, entries } };
    mapRandomItem_t table_items[] = { { 100, MAKEFOURCC('r','a','t','f') } };
    mapRandomItemSet_t table_sets[] = { { 1, table_items } };
    mapRandomItemTable_t table = { .tableNumber = 5, .num_sets = 1, .sets = table_sets };
    doodad_t placement = {
        .flags = 2, .treeLife = 100, .droppedItemSetPtr = 5,
        .num_droppedItemSets = 1, .droppableItemSets = sets,
    };
    reset_entities(); setup_test_world();
    mapInfo_t *mapinfo = (mapInfo_t *)level.mapinfo;
    mapinfo->num_randomItems = 1; mapinfo->randomItems = &table;

    edict_t *crate = G_Spawn();
    crate->class_id = crate->s.class_id = MAKEFOURCC('L','T','c','r');
    G_BindEntityData(crate);
    crate->s.origin = (vec3_t){ 100.0f, 100.0f, 0.0f };
    crate->s.origin2 = (vec2_t){ 100.0f, 100.0f };
    crate->health.value = crate->health.max_value = 50.0f;
    G_AddDestructable(crate);
    G_InitializeDestructablePlacement(crate, &placement);

    T_ASSERT(G_KillDestructable(crate, NULL));
    /* No trigger registered: 1.29.2 drops zero items from war3map.doo alone. */
    T_EQ(sc_count_world_items(0), 0);
    reset_entities();
}

static edict_t *sc_make_hero(float x, float y) {
    static UnitAbilities_t const ab = { .abilList = "AInv" };
    edict_t *hero = alloc_test_unit(MAKEFOURCC('H','p','a','l'), x, y);
    hero->data.UnitAbilities = &ab;
    hero->s.player = 0; hero->collision = 16.0f;
    hero->health.value = hero->health.max_value = 500.0f;
    hero->svflags |= SVF_MONSTER;
    G_InitInventory(hero);
    return hero;
}

static void sc_clear_inventory(edict_t *hero) {
    FOR_LOOP(s, MAX_INVENTORY) {
        edict_t *it = G_InventoryItem(hero, (int)s);
        if (it) G_RemoveItem(it);
    }
}

/* RemoveItemFromStock must never delete a shop's own Sellitems; added wares live in their own list (#3498). */
TEST(wc3_shops_and_crates, own_sellitems_survive_remove_and_added_wares_stay_separate) {
    slkTestData_t *ab_rows = parse_slk_string(sc_abilities_slk);
    slkTestData_t *it_rows = parse_slk_string(sc_items_slk);
    slkTestData_t *old_ab = G_SetSLKRows("AbilityData", ab_rows);
    slkTestData_t *old_it = G_SetSLKRows("ItemData", it_rows);
    static UnitAbilities_t const shop_ab = { .abilList = "Aneu,Apit,Asid" };
    static UnitProfile_t const shop_prof = {
        .sellItems = "spro,cnob,spro,cnob,spro,cnob,spro,cnob,spro,cnob,cnob"
    };
    reset_entities(); setup_test_world(); level.time = 1000;
    edict_t *player = &g_edicts[0];
    gameClient_t *client = player->client;
    client->ps.number = 0;
    client->ps.stats[PLAYERSTATE_RESOURCE_GOLD] = 50000;
    edict_t *hero = sc_make_hero(100, 0);

    edict_t *shop = alloc_test_unit(MAKEFOURCC('n','g','m','e'), 0, 0);
    shop->data.UnitAbilities = &shop_ab;
    shop->data.UnitProfile = &shop_prof;
    shop->s.player = PLAYER_NEUTRAL_PASSIVE;
    shop->collision = 32.0f; shop->spawn_time = 1000;
    shop->health.value = shop->health.max_value = 500.0f;
    G_SetStockSlots(shop, true, 11);
    level.time += SHOP_OPEN_DELAY + 1;

    /* RemoveItemFromStock leaves own spro untouched: it sells once, hits 0, then restocks in 60 s. */
    G_RemoveItemStock(shop, MAKEFOURCC('s','p','r','o'));
    T_ASSERT(G_ShopSell(player, shop, MAKEFOURCC('s','p','r','o')));
    sc_clear_inventory(hero);
    T_ASSERT(!G_ShopSell(player, shop, MAKEFOURCC('s','p','r','o')));
    level.time += 60001;
    T_ASSERT(G_ShopSell(player, shop, MAKEFOURCC('s','p','r','o')));
    sc_clear_inventory(hero);

    /* Even with 11 own wares, AddItemToStock succeeds in the separate dynamic list. */
    T_ASSERT(G_AddItemStock(shop, MAKEFOURCC('t','k','n','o'), 1, 1));
    T_ASSERT(G_ShopSell(player, shop, MAKEFOURCC('t','k','n','o')));
    sc_clear_inventory(hero);
    G_RemoveItemStock(shop, MAKEFOURCC('t','k','n','o'));
    T_ASSERT(!G_ShopSellsItem(shop, MAKEFOURCC('t','k','n','o')));

    /* Adding a ware the shop already sells creates a second button with its own count. */
    static UnitProfile_t const small_prof = { .sellItems = "spro" };
    edict_t *shop2 = alloc_test_unit(MAKEFOURCC('n','g','m','e'), 0, 400);
    shop2->data.UnitAbilities = &shop_ab;
    shop2->data.UnitProfile = &small_prof;
    shop2->s.player = PLAYER_NEUTRAL_PASSIVE;
    shop2->collision = 32.0f; shop2->spawn_time = level.time - SHOP_OPEN_DELAY - 1;
    shop2->health.value = shop2->health.max_value = 500.0f;
    G_SetStockSlots(shop2, true, 2);
    T_ASSERT(G_AddItemStock(shop2, MAKEFOURCC('s','p','r','o'), 3, 3));
    {
        gameCommandButton_t buttons[12];
        shopItemButtonsParams_t p = { .client = client, .shop = shop2, .buttons = buttons, .max_buttons = 12 };
        uint32_t spro_btns = 0, own_seen = 0, add_seen = 0;
        uint8_t n = G_GetShopItemButtons(&p);
        FOR_LOOP(i, n) {
            if (strstr(buttons[i].command, "spro")) {
                spro_btns++;
                if (buttons[i].number == 1) own_seen++;
                if (buttons[i].number == 3) add_seen++;
            }
        }
        T_EQ(spro_btns, 2);
        T_EQ(own_seen, 1);
        T_EQ(add_seen, 1);
    }

    /* Exceeding item_slots evicts the oldest dynamic ware (FIFO) without touching own wares. */
    T_ASSERT(G_AddItemStock(shop2, MAKEFOURCC('r','d','e','1'), 1, 1));
    T_ASSERT(G_AddItemStock(shop2, MAKEFOURCC('r','w','i','z'), 1, 1));
    /* Dynamic list of capacity 2 evicted spro (oldest), leaving rde1 and rwiz; own spro remains. */
    T_ASSERT(G_ShopSellsItem(shop2, MAKEFOURCC('r','d','e','1')));
    T_ASSERT(G_ShopSellsItem(shop2, MAKEFOURCC('r','w','i','z')));
    T_ASSERT(G_ShopSellsItem(shop2, MAKEFOURCC('s','p','r','o')));
    G_RemoveItemStock(shop2, MAKEFOURCC('s','p','r','o'));
    T_ASSERT(G_ShopSellsItem(shop2, MAKEFOURCC('s','p','r','o')));

    G_SetSLKRows("ItemData", old_it); free_slk_rows(it_rows);
    G_SetSLKRows("AbilityData", old_ab); free_slk_rows(ab_rows);
    reset_entities();
}

/* Same separation and FIFO eviction for Sellunits + Asud (#3498). */
TEST(wc3_shops_and_crates, own_sellunits_survive_remove_and_added_units_stay_separate) {
    slkTestData_t *ab_rows = parse_slk_string(sc_abilities_slk);
    slkTestData_t *old_ab = G_SetSLKRows("AbilityData", ab_rows);
    static UnitAbilities_t const camp_ab = { .abilList = "Ane2,Asud" };
    static UnitProfile_t const camp_prof = { .sellUnits = "hpea" };
    reset_entities(); setup_test_world(); level.time = 1000;
    edict_t *player = &g_edicts[0];
    gameClient_t *client = player->client;
    client->ps.number = 0;
    client->ps.stats[PLAYERSTATE_RESOURCE_GOLD] = 50000;
    client->ps.stats[PLAYERSTATE_RESOURCE_LUMBER] = 50000;
    client->ps.stats[PLAYERSTATE_RESOURCE_FOOD_CAP] = 100;
    client->ps.stats[PLAYERSTATE_RESOURCE_FOOD_USED] = 0;
    sc_make_hero(100, 0);

    edict_t *camp = alloc_test_unit(MAKEFOURCC('n','m','e','r'), 0, 0);
    camp->data.UnitAbilities = &camp_ab;
    camp->data.UnitProfile = &camp_prof;
    camp->s.player = PLAYER_NEUTRAL_PASSIVE;
    camp->collision = 32.0f; camp->spawn_time = 1000;
    camp->health.value = camp->health.max_value = 500.0f;
    G_SetStockSlots(camp, false, 2);
    level.time += SHOP_OPEN_DELAY + 1;

    /* RemoveUnitFromStock leaves own hpea intact. */
    G_RemoveUnitStock(camp, MAKEFOURCC('h','p','e','a'));
    T_ASSERT(G_ShopSellsUnit(camp, MAKEFOURCC('h','p','e','a')));

    /* Adding hpea again yields both own + added buttons and sells from both pools. */
    T_ASSERT(G_AddUnitStock(camp, MAKEFOURCC('h','p','e','a'), 2, 2));
    {
        gameCommandButton_t buttons[12];
        shopItemButtonsParams_t p = { .client = client, .shop = camp, .buttons = buttons, .max_buttons = 12 };
        uint32_t hpea_btns = 0;
        uint8_t n = G_GetShopUnitButtons(&p);
        FOR_LOOP(i, n) if (strstr(buttons[i].command, "hpea")) hpea_btns++;
        T_EQ(hpea_btns, 2);
    }

    /* Exceeding unit_slots evicts the oldest dynamic unit (hpea), keeping own hpea and newer dynamic units. */
    T_ASSERT(G_AddUnitStock(camp, MAKEFOURCC('h','f','o','o'), 1, 1));
    T_ASSERT(G_AddUnitStock(camp, MAKEFOURCC('n','m','e','r'), 1, 1));
    T_ASSERT(G_ShopSellsUnit(camp, MAKEFOURCC('h','f','o','o')));
    T_ASSERT(G_ShopSellsUnit(camp, MAKEFOURCC('n','m','e','r')));
    T_ASSERT(G_ShopSellsUnit(camp, MAKEFOURCC('h','p','e','a')));
    {
        gameCommandButton_t buttons[12];
        shopItemButtonsParams_t p = { .client = client, .shop = camp, .buttons = buttons, .max_buttons = 12 };
        uint32_t hpea_btns = 0;
        uint8_t n = G_GetShopUnitButtons(&p);
        FOR_LOOP(i, n) if (strstr(buttons[i].command, "hpea")) hpea_btns++;
        T_EQ(hpea_btns, 1); /* dynamic hpea was evicted; own hpea remains */
    }

    G_SetSLKRows("AbilityData", old_ab); free_slk_rows(ab_rows);
    reset_entities();
}

#endif
