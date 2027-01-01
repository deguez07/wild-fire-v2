# Item Locations

Where every item can be obtained in Wild Fire. The item list and categories follow [Serebii's FireRed/LeafGreen item page](https://www.serebii.net/fireredleafgreen/items.shtml). The locations come from this repository, not from Serebii, so they reflect the hack's changes.

> **Keep in sync:** this document must track every item source in the game. It is generated, so don't edit it by hand. Whenever you modify any of the following, regenerate it in the same change:
>
> ```bash
> python3 tools/item_locations/generate_item_locations.py
> ```
>
> - a Poké Mart's stock (`pokemart` lists in `data/maps/*/scripts.inc`), including the Celadon Dept. Store, Two Island, Indigo Plateau, and Trainer Tower shops
> - an item ball (`data/scripts/item_ball_scripts.inc`, or an `OBJ_EVENT_GFX_ITEM_BALL` object in `data/maps/*/map.json`)
> - a hidden item (`hidden_item` bg events in `data/maps/*/map.json`) or the respawning list in `src/renewable_hidden_items.c`
> - an item gift or drop script (`giveitem`, `giveitem_msg`, `additem`, or `msgreceiveditem` in `data/maps/*/scripts.inc`)
> - the Celadon Game Corner prizes, the Celadon Dept. Store Roof vending machines and drink trades, or the Cerulean City Berry Powder exchange
> - the prize tables in `src/trainer_tower.c`, `src/field_specials.c` (Resort Gorgeous), `src/pokemon_jump.c`, or `src/dodrio_berry_picking.c`
>
> Run it with `--check` to confirm the document is current. If you add a new kind of item source (a new shop type, a gift that sets the item through a variable, or a C-side reward table), teach the generator about it too. If a TM changes in the Viridian City, Pewter City, Cerulean City, or Vermilion City mart, also update [`available-tms.md`](available-tms.md) and [`missing-tms.md`](missing-tms.md).

## How to read the tables

- **Overworld locations**: every source except shops. A plain map name is an item ball. Tags in parentheses give other sources:
  - `(hidden)`: hidden item, picked up by pressing A on its spot.
  - `(hidden, respawns)`: hidden item that can come back (see `src/renewable_hidden_items.c`).
  - `(gift)`: given by an NPC or a script event.
  - `(prize)`, `(reward)`: random prize from Trainer Tower or Resort Gorgeous.
  - `(link minigame)`: prize from a wireless minigame. These need at least two players.
  - `Mystery Gift event`: only available through a distribution event.
- **Buying locations**: Poké Marts, plus the Celadon City Game Corner (coins), the Celadon City Dept. Store Roof vending machines, the Cerulean City Berry Powder exchange, and the Battle Frontier's Exchange Service Corner (Battle Points).
- `×N` means the item appears N times on that map.
- `—` means no source in the game. Some items on the Serebii page, such as Shoal Salt or the Shards, cannot be obtained in FireRed/LeafGreen at all.
- Not tracked: items held by wild Pokémon and items found by the Pickup ability.

## Poké Balls

| Item | Overworld locations | Buying locations |
|------|---------------------|------------------|
| Great Ball | Route 4 (hidden) | Celadon City Dept. Store 2F<br>Cerulean City Mart<br>Lavender Town Mart<br>Pewter City Mart<br>Saffron City Mart<br>Trainer Tower Lobby (mart)<br>Two Island (mart)<br>Vermilion City Mart<br>Viridian City Mart |
| Master Ball | Silph Co. 11F (gift) | Celadon City Dept. Store 2F (after showing Prof. Oak all 386 Pokémon) |
| Poké Ball | Pallet Town Professor Oak's Lab (gift)<br>Pewter City (hidden) | Celadon City Dept. Store 2F<br>Cerulean City Mart<br>Pewter City Mart<br>Viridian City Mart |
| Safari Ball | Safari Zone (handed out each visit, Safari Zone only) | — |
| Ultra Ball | Cerulean Cave 1F (hidden)<br>Four Island (hidden, respawns)<br>Mt. Ember Exterior (hidden)<br>One Island Treasure Beach (hidden, respawns)<br>Route 23 (hidden)<br>Silph Co. 2F (hidden)<br>Six Island Green Path (hidden, respawns)<br>Victory Road 1F (hidden) | Battle Frontier Mart<br>Celadon City Dept. Store 2F<br>Cerulean City Mart<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Lavender Town Mart<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart<br>Trainer Tower Lobby (mart)<br>Two Island (mart)<br>Vermilion City Mart |

## Evolutionary Items

| Item | Overworld locations | Buying locations |
|------|---------------------|------------------|
| Deep Sea Scale | Route 9 | Celadon City Dept. Store 4F |
| Deep Sea Tooth | Route 9 | Celadon City Dept. Store 4F |
| Dragon Scale | S.S. Anne B1F Room 5<br>Six Island Water Path<br>Trainer Tower (prize) | Celadon City Dept. Store 4F |
| Fire Stone | Mt. Ember Exterior (hidden)<br>S.S. Anne B1F Room 2 | Celadon City Dept. Store 4F |
| King's Rock | Rock Tunnel 1F<br>Seven Island Sevault Canyon<br>Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Celadon City Dept. Store 4F |
| Leaf Stone | Rock Tunnel 1F<br>Safari Zone Center (hidden) | Celadon City Dept. Store 4F |
| Metal Coat | Five Island Memorial Pillar<br>S.S. Anne Kitchen<br>Trainer Tower (prize) | Celadon City Dept. Store 4F |
| Moon Stone | Mt. Moon 1F<br>Mt. Moon B2F (hidden)<br>Pokémon Mansion 1F (hidden)<br>S.S. Anne 1F Room 2<br>Two Island Joyful Game Corner (gift) | Celadon City Dept. Store 4F |
| Sun Stone | S.S. Anne 2F Room 2 | Celadon City Dept. Store 4F |
| Thunderstone | Power Plant (hidden)<br>S.S. Anne B1F Room 3 | Celadon City Dept. Store 4F |
| Up-Grade | Five Island Rocket Warehouse<br>Route 2<br>Trainer Tower (prize) | Celadon City Dept. Store 4F |
| Water Stone | S.S. Anne 2F Room 4<br>Seafoam Islands B4F (hidden) | Celadon City Dept. Store 4F |

## Key Items

| Item | Overworld locations | Buying locations |
|------|---------------------|------------------|
| Aurora Ticket | Mystery Gift event<br>Pallet Town Professor Oak's Lab (gift) | — |
| Berry Pouch | Automatic with the first Berry obtained | — |
| Bike Voucher | Vermilion City Pokémon Fan Club (gift) | — |
| Card Key | Silph Co. 5F | — |
| Coin Case | Celadon City Restaurant (gift) | — |
| Exp. Share | — | — |
| Gold Teeth | Safari Zone West | — |
| Good Rod | Viridian City House (gift) | — |
| Lift Key | Rocket Hideout B4F (gift) | — |
| Meteorite | One Island Pokémon Center 1F (gift) | — |
| MysticTicket | Mystery Gift event<br>Pallet Town Professor Oak's Lab (gift) | — |
| Oak's Parcel | Viridian City Mart (gift) | — |
| Old Rod | Viridian City House (gift) | — |
| Poké Flute | Lavender Town Volunteer Pokémon House (gift) | — |
| Powder Jar | Cerulean City House 5 (gift) | — |
| Rainbow Pass | One Island Pokémon Center 1F (gift) | — |
| Ruby | Mt. Ember Ruby Path B3F (gift) | — |
| S.S. Ticket | Route 25 Sea Cottage (gift) | — |
| Sapphire | Five Island Rocket Warehouse (gift) | — |
| Secret Key | Pokémon Mansion B1F | — |
| Silph Scope | Rocket Hideout B4F (gift) | — |
| Squirtbottle | — | — |
| Super Rod | Viridian City House (gift) | — |
| TM Case | Automatic with the first TM obtained | — |
| Tea | Celadon City Condominiums 1F (gift) | — |
| Town Map | One Island Pokémon Center 1F (gift)<br>Pallet Town Rival's House (gift) | — |
| Tri Pass | One Island Pokémon Center 1F (gift) | — |
| Vs. Seeker | Viridian City School (gift) | — |

## Miscellaneous Items

| Item | Overworld locations | Buying locations |
|------|---------------------|------------------|
| Big Mushroom | Mt. Moon B1F (hidden, respawns) ×3<br>Pokémon Tower 5F (hidden) | — |
| Big Pearl | Five Island Memorial Pillar (hidden, respawns)<br>Five Island Resort Gorgeous (reward)<br>One Island Treasure Beach (hidden, respawns)<br>Safari Zone West<br>Seven Island Trainer Tower (hidden, respawns) | — |
| Black Flute | Safari Zone East | — |
| Blue Flute | Safari Zone North | — |
| Blue Shard | — | — |
| Escape Rope | Rocket Hideout B1F<br>Route 11 (hidden) | Celadon City Dept. Store 2F<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Lavender Town Mart<br>Saffron City Mart<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart<br>Trainer Tower Lobby (mart) |
| Fluffy Tail | — | — |
| Green Shard | — | — |
| Heart Scale | Seven Island Tanoby Ruins (hidden, respawns) ×4 | — |
| Max Repel | Three Island Bond Bridge (hidden) | Battle Frontier Mart<br>Celadon City Dept. Store 2F<br>Cerulean City Mart<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Lavender Town Mart<br>Saffron City Mart<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart<br>Trainer Tower Lobby (mart)<br>Vermilion City Mart |
| Nugget | Five Island Resort Gorgeous (reward)<br>Rocket Hideout B3F (hidden)<br>Route 24 (gift)<br>Safari Zone Center<br>Safari Zone East<br>Saffron City Copycat's House 2F (hidden)<br>Seafoam Islands B3F (hidden)<br>Seven Island Sevault Canyon<br>Silph Co. 8F (hidden)<br>Three Island Dunsparce Tunnel (gift)<br>Three Island Dunsparce Tunnel (hidden) | — |
| Pearl | Five Island Resort Gorgeous (reward)<br>Four Island (hidden, respawns)<br>One Island Treasure Beach (hidden, respawns) ×2<br>Route 21 North (hidden, respawns)<br>Seven Island Trainer Tower (hidden, respawns)<br>Three Island Bond Bridge (hidden, respawns) | — |
| Poké Doll | — | — |
| Red Flute | — | — |
| Red Shard | — | — |
| Repel | — | Celadon City Dept. Store 2F<br>Pewter City Mart |
| Shoal Salt | — | — |
| Shoal Shell | — | — |
| Star Piece | Five Island Resort Gorgeous (hidden, respawns)<br>Five Island Resort Gorgeous (reward)<br>Mt. Moon B2F<br>One Island Treasure Beach (hidden, respawns)<br>Safari Zone West<br>Six Island Outcast Island (hidden, respawns) | — |
| Stardust | Five Island Resort Gorgeous (hidden, respawns) ×2<br>Five Island Resort Gorgeous (reward)<br>One Island Treasure Beach (hidden, respawns) ×2<br>Route 20 (hidden, respawns)<br>Three Island Bond Bridge (hidden, respawns) | — |
| Super Repel | — | Celadon City Dept. Store 2F<br>Vermilion City Mart |
| TinyMushroom | Mt. Moon B1F (hidden, respawns) ×3 | — |
| White Flute | Safari Zone North | — |
| Yellow Flute | — | Celadon City Game Corner Prize Room (coins) |
| Yellow Shard | — | — |

## Recovery Items

| Item | Overworld locations | Buying locations |
|------|---------------------|------------------|
| Antidote | Underground Path East West Tunnel (hidden, respawns)<br>Underground Path North South Tunnel (hidden, respawns)<br>Viridian Forest (hidden) | Celadon City Dept. Store 2F<br>Pewter City Mart<br>Viridian City Mart |
| Awakening | Underground Path East West Tunnel (hidden, respawns)<br>Underground Path North South Tunnel (hidden, respawns) | Celadon City Dept. Store 2F |
| Berry Juice | — | — |
| Burn Heal | Underground Path East West Tunnel (hidden, respawns)<br>Underground Path North South Tunnel (hidden, respawns) | Celadon City Dept. Store 2F<br>Pewter City Mart<br>Viridian City Mart |
| Elixir | Pokémon Mansion B1F (hidden)<br>Route 25 (hidden)<br>Silph Co. 5F (hidden) | Lavender Town Mart |
| EnergyPowder | — | Cerulean City House 5 (Berry Powder exchange) |
| Energy Root | — | Cerulean City House 5 (Berry Powder exchange) |
| Ether | Mt. Moon B2F (hidden)<br>Route 25 (hidden)<br>Route 9 (hidden)<br>Underground Path East West Tunnel (hidden, respawns)<br>Underground Path North South Tunnel (hidden, respawns) | — |
| Fresh Water | — | Celadon City Dept. Store Roof (vending machine)<br>Two Island (mart) |
| Full Heal | — | Battle Frontier Mart<br>Celadon City Dept. Store 2F<br>Cerulean City Mart<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Lavender Town Mart<br>Saffron City Mart<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart<br>Trainer Tower Lobby (mart)<br>Vermilion City Mart |
| Full Restore | Pokémon Mansion B1F<br>Route 17 (hidden)<br>Route 23 (hidden)<br>Seafoam Islands 1F<br>Three Island (gift)<br>Victory Road 1F (hidden)<br>Victory Road 2F | Battle Frontier Mart<br>Celadon City Dept. Store 2F<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart<br>Trainer Tower Lobby (mart) |
| Heal Powder | — | Cerulean City House 5 (Berry Powder exchange) |
| Hyper Potion | Rocket Hideout B1F<br>Route 12 (hidden)<br>S.S. Anne B1F Corridor (hidden) | Battle Frontier Mart<br>Celadon City Dept. Store 2F<br>Cerulean City Mart<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Lavender Town Mart<br>Saffron City Mart<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart<br>Trainer Tower Lobby (mart)<br>Vermilion City Mart |
| Ice Heal | Underground Path East West Tunnel (hidden, respawns)<br>Underground Path North South Tunnel (hidden, respawns) | Celadon City Dept. Store 2F |
| Lava Cookie | S.S. Anne Exterior (hidden) | Two Island (mart) |
| Lemonade | — | Celadon City Dept. Store Roof (vending machine)<br>Two Island (mart) |
| Max Elixir | Power Plant<br>Power Plant (hidden)<br>Route 17 (hidden)<br>Route 23 (hidden)<br>Seven Island Sevault Canyon | — |
| Max Ether | Route 10 (hidden)<br>Route 23 (hidden)<br>Vermilion City (hidden) | — |
| Max Potion | Silph Co. 9F (hidden) | Battle Frontier Mart<br>Celadon City Dept. Store 2F<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart<br>Trainer Tower Lobby (mart) |
| Max Revive | Five Island Lost Cave Room 13<br>Fuchsia City (hidden)<br>Power Plant<br>Route 17 (hidden)<br>Seafoam Islands B1F | Celadon City Dept. Store 2F<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart |
| Moomoo Milk | — | Two Island (mart) |
| Parlyze Heal | Route 2<br>Underground Path East West Tunnel (hidden, respawns)<br>Underground Path North South Tunnel (hidden, respawns) | Celadon City Dept. Store 2F<br>Pewter City Mart<br>Viridian City Mart |
| Potion | Player's PC (new game)<br>Route 1 (gift)<br>Underground Path East West Tunnel (hidden, respawns)<br>Underground Path North South Tunnel (hidden, respawns)<br>Viridian Forest (hidden) | Cerulean City Mart<br>Pewter City Mart<br>Viridian City Mart |
| Revival Herb | — | Cerulean City House 5 (Berry Powder exchange) |
| Revive | Safari Zone West (hidden)<br>Silph Co. 11F (hidden)<br>Two Island | Battle Frontier Mart<br>Celadon City Dept. Store 2F<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Lavender Town Mart<br>Saffron City Mart<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart<br>Trainer Tower Lobby (mart)<br>Vermilion City Mart |
| Sacred Ash | Navel Rock Summit (hidden) | — |
| Soda Pop | — | Celadon City Dept. Store Roof (vending machine)<br>Two Island (mart) |
| Super Potion | Route 10 (hidden) | Cerulean City Mart<br>Pewter City Mart<br>Vermilion City Mart<br>Viridian City Mart |

## Battle Effect Items

| Item | Overworld locations | Buying locations |
|------|---------------------|------------------|
| Dire Hit | — | Celadon City Dept. Store 5F |
| Guard Spec. | — | Celadon City Dept. Store 5F |
| X Accuracy | — | Celadon City Dept. Store 5F |
| X Attack | — | Celadon City Dept. Store 5F |
| X Defense | — | Celadon City Dept. Store 5F |
| X Special | — | Celadon City Dept. Store 5F |
| X Speed | — | Celadon City Dept. Store 5F |

## Fossils

| Item | Overworld locations | Buying locations |
|------|---------------------|------------------|
| Dome Fossil | Mt. Moon B2F (gift) | Celadon City Game Corner Prize Room (coins) |
| Helix Fossil | Mt. Moon B2F (gift) | Celadon City Game Corner Prize Room (coins) |
| Old Amber | Pewter City Museum 1F (gift)<br>Route 4 | Celadon City Game Corner Prize Room (coins) |

## Berries

| Item | Overworld locations | Buying locations |
|------|---------------------|------------------|
| Aguav Berry | Pokémon Jump (link minigame) | Celadon City Dept. Store 5F |
| Apicot Berry | Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Aspear Berry | Route 7 (hidden) | Celadon City Dept. Store 5F |
| Belue Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Bluk Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Cheri Berry | Route 10 (hidden)<br>S.S. Anne Kitchen (hidden)<br>Seven Island Sevault Canyon (hidden) | Celadon City Dept. Store 5F |
| Chesto Berry | Route 10 (hidden)<br>S.S. Anne Kitchen (hidden) | Celadon City Dept. Store 5F |
| Cornn Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Durin Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Enigma Berry | — | — |
| Figy Berry | Pokémon Jump (link minigame) | Celadon City Dept. Store 5F |
| Ganlon Berry | Route 14 (hidden)<br>Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Grepa Berry | Dodrio Berry Picking (link minigame)<br>Route 6 (hidden) | Celadon City Dept. Store 5F |
| Hondew Berry | Dodrio Berry Picking (link minigame)<br>Route 10 (hidden)<br>Route 25 (hidden)<br>Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Iapapa Berry | Pokémon Jump (link minigame)<br>Three Island Berry Forest (gift) | Celadon City Dept. Store 5F |
| Kelpsy Berry | Dodrio Berry Picking (link minigame)<br>Route 24 (hidden)<br>Six Island Water Path (hidden)<br>Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Lansat Berry | Battle Frontier Scott's House (gift)<br>Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Leppa Berry | Pokémon Jump (link minigame)<br>Route 3 (hidden)<br>Six Island (hidden)<br>Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Liechi Berry | Route 23 (hidden)<br>Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Lum Berry | Pokémon Jump (link minigame)<br>Route 4 (hidden)<br>Route 8 (hidden)<br>Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Mago Berry | Pokémon Jump (link minigame) | Celadon City Dept. Store 5F |
| Magost Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Nanab Berry | Dodrio Berry Picking (link minigame)<br>Seven Island Trainer Tower (hidden) | Celadon City Dept. Store 5F |
| Nomel Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Oran Berry | — | Celadon City Dept. Store 5F |
| Pamtre Berry | Dodrio Berry Picking (link minigame)<br>Five Island Memorial Pillar (hidden) | Celadon City Dept. Store 5F |
| Pecha Berry | Route 8 (hidden)<br>S.S. Anne Kitchen (hidden) | Celadon City Dept. Store 5F |
| Persim Berry | Route 23 (hidden) | Celadon City Dept. Store 5F |
| Petaya Berry | Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Pinap Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Pomeg Berry | Dodrio Berry Picking (link minigame)<br>Route 4 (hidden)<br>Six Island Water Path (hidden)<br>Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Qualot Berry | Dodrio Berry Picking (link minigame)<br>Route 25 (hidden) | Celadon City Dept. Store 5F |
| Rabuta Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Rawst Berry | Route 8 (hidden)<br>Seven Island Sevault Canyon Entrance (hidden) | Celadon City Dept. Store 5F |
| Razz Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Salac Berry | Route 23 (hidden)<br>Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Sitrus Berry | Five Island Memorial Pillar (hidden)<br>Pokémon Jump (link minigame)<br>Route 23 (hidden)<br>Six Island Water Path (hidden)<br>Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Spelon Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Starf Berry | Battle Frontier Scott's House (gift) | Celadon City Dept. Store 5F |
| Tamato Berry | Dodrio Berry Picking (link minigame)<br>Route 9 (hidden)<br>Three Island Berry Forest (hidden, respawns) | Celadon City Dept. Store 5F |
| Watmel Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Wepear Berry | Dodrio Berry Picking (link minigame) | Celadon City Dept. Store 5F |
| Wiki Berry | Pokémon Jump (link minigame) | Celadon City Dept. Store 5F |

## Hold Items

| Item | Overworld locations | Buying locations |
|------|---------------------|------------------|
| Amulet Coin | Viridian Forest | Celadon City Game Corner Prize Room (coins) |
| Black Belt | Rocket Hideout B2F | Celadon City Game Corner Prize Room (coins) |
| Black Glasses | Rocket Hideout B3F | Celadon City Game Corner Prize Room (coins) |
| Blue Scarf | Rocket Hideout B2F | — |
| BrightPowder | Rocket Hideout B2F<br>Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Celadon City Game Corner Prize Room (coins) |
| Charcoal | Rocket Hideout B2F | Celadon City Game Corner Prize Room (coins) |
| Choice Band | Trainer Tower (prize)<br>Viridian Forest | Battle Frontier Exchange Service Corner (Battle Points)<br>Celadon City Game Corner Prize Room (coins) |
| Cleanse Tag | Pokémon Tower 5F | Celadon City Game Corner Prize Room (coins) |
| Deep Sea Scale | Route 9 | Celadon City Dept. Store 4F |
| Deep Sea Tooth | Route 9 | Celadon City Dept. Store 4F |
| Dragon Fang | Rocket Hideout B3F | Celadon City Dept. Store 4F |
| Exp. Share | — | — |
| Everstone | Rocket Hideout B4F | Celadon City Game Corner Prize Room (coins) |
| Focus Band | Mt. Moon 1F | Battle Frontier Exchange Service Corner (Battle Points)<br>Celadon City Game Corner Prize Room (coins) |
| Green Scarf | Rocket Hideout B4F | — |
| Hard Stone | Rocket Hideout B4F | Celadon City Game Corner Prize Room (coins) |
| King's Rock | Rock Tunnel 1F<br>Seven Island Sevault Canyon<br>Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Celadon City Dept. Store 4F |
| Lax Incense | Five Island Lost Cave Room 11 | Celadon City Game Corner Prize Room (coins) |
| Leftovers | Route 12 (hidden)<br>Route 16 (hidden)<br>Viridian Forest | Battle Frontier Exchange Service Corner (Battle Points)<br>Celadon City Game Corner Prize Room (coins) |
| Light Ball | Mt. Moon 1F | Celadon City Game Corner Prize Room (coins) |
| Lucky Egg | Safari Zone East<br>Safari Zone West<br>Viridian City | Celadon City Game Corner Prize Room (coins) |
| Lucky Punch | Mt. Moon B2F<br>Seven Island Sevault Canyon House | Celadon City Game Corner Prize Room (coins) |
| Macho Brace | Viridian City Gym (hidden) | Celadon City Game Corner Prize Room (coins) |
| Magnet | Pokémon Tower 3F | Celadon City Game Corner Prize Room (coins) |
| Mental Herb | Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Celadon City Game Corner Prize Room (coins) |
| Metal Coat | Five Island Memorial Pillar<br>S.S. Anne Kitchen<br>Trainer Tower (prize) | Celadon City Dept. Store 4F |
| Metal Powder | Mt. Moon B2F | Celadon City Game Corner Prize Room (coins) |
| Miracle Seed | Pokémon Tower 4F | Celadon City Game Corner Prize Room (coins) |
| Mystic Water | Pokémon Tower 4F | Celadon City Game Corner Prize Room (coins) |
| Never-Melt Ice | Four Island Icefall Cave B1F | Celadon City Game Corner Prize Room (coins) |
| Pink Scarf | Pokémon Tower 4F | — |
| Poison Barb | Pokémon Tower 5F | Celadon City Game Corner Prize Room (coins) |
| Quick Claw | Safari Zone North | Battle Frontier Exchange Service Corner (Battle Points)<br>Celadon City Game Corner Prize Room (coins) |
| Red Scarf | Pokémon Tower 6F | — |
| Scope Lens | Route 15<br>Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Celadon City Game Corner Prize Room (coins) |
| Sea Incense | Five Island Lost Cave Room 12 | Celadon City Game Corner Prize Room (coins) |
| Sharp Beak | Silph Co. 3F | Celadon City Game Corner Prize Room (coins) |
| Shell Bell | Mt. Moon 1F<br>Viridian Forest | Celadon City Game Corner Prize Room (coins) |
| Silk Scarf | Five Island Lost Cave Room 10 | Celadon City Game Corner Prize Room (coins) |
| SilverPowder | Silph Co. 4F | Celadon City Game Corner Prize Room (coins) |
| Smoke Ball | Safari Zone East | Celadon City Game Corner Prize Room (coins) |
| Soft Sand | Silph Co. 4F | Celadon City Game Corner Prize Room (coins) |
| Soothe Bell | Pokémon Tower 7F (hidden) | Celadon City Game Corner Prize Room (coins) |
| Soul Dew | Silph Co. 4F | Celadon City Game Corner Prize Room (coins) |
| Spell Tag | Silph Co. 4F | Celadon City Game Corner Prize Room (coins) |
| Stick | Mt. Moon B2F | Celadon City Game Corner Prize Room (coins) |
| Thick Club | Mt. Moon 1F | Celadon City Game Corner Prize Room (coins) |
| TwistedSpoon | Silph Co. 5F | Celadon City Game Corner Prize Room (coins) |
| White Herb | Five Island Memorial Pillar (hidden)<br>One Island Kindle Road<br>Silph Co. 5F<br>Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Celadon City Game Corner Prize Room (coins) |
| Yellow Scarf | Silph Co. 6F | — |

## Other Items (not on the Serebii page)

Items obtainable in Wild Fire that the Serebii list does not cover (vitamins, extra Poké Balls, and custom key items, for example).

| Item | Overworld locations | Buying locations |
|------|---------------------|------------------|
| Net Ball | Five Island Rocket Warehouse (hidden)<br>Rocket Hideout B4F (hidden)<br>Six Island Outcast Island (hidden, respawns)<br>Viridian City House (gift) | Celadon City Dept. Store 2F<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Lavender Town Mart<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart<br>Vermilion City Mart |
| Nest Ball | Five Island Resort Gorgeous (hidden, respawns)<br>Five Island Rocket Warehouse (hidden)<br>Rocket Hideout B4F (hidden)<br>Six Island Water Path House 1 (gift) | — |
| Repeat Ball | — | Two Island (mart) |
| Timer Ball | One Island Treasure Beach (hidden, respawns) | Celadon City Dept. Store 2F<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Lavender Town Mart<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart<br>Two Island (mart)<br>Vermilion City Mart |
| Luxury Ball | Five Island Resort Gorgeous (reward) | — |
| HP Up | Artisan Cave B1F<br>Silph Co. 10F (hidden)<br>Silph Co. 6F<br>Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Battle Frontier Mart<br>Celadon City Dept. Store 5F<br>Cerulean City House 5 (Berry Powder exchange) |
| Protein | Artisan Cave B1F (hidden)<br>Silph Co. 3F (hidden)<br>Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Battle Frontier Mart<br>Celadon City Dept. Store 5F<br>Cerulean City House 5 (Berry Powder exchange) |
| Iron | Artisan Cave B1F (hidden)<br>Pokémon Mansion 3F<br>Route 12<br>Silph Co. 4F (hidden)<br>Silph Co. 8F<br>Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Battle Frontier Mart<br>Celadon City Dept. Store 5F<br>Cerulean City House 5 (Berry Powder exchange) |
| Carbos | Artisan Cave 1F<br>Silph Co. 10F<br>Silph Co. 6F (hidden)<br>Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Battle Frontier Mart<br>Celadon City Dept. Store 5F<br>Cerulean City House 5 (Berry Powder exchange) |
| Calcium | Artisan Cave B1F (hidden)<br>Pokémon Mansion 2F<br>Silph Co. 7F<br>Silph Co. 9F (hidden)<br>Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Battle Frontier Mart<br>Celadon City Dept. Store 5F<br>Cerulean City House 5 (Berry Powder exchange) |
| Rare Candy | Cerulean City (hidden)<br>Five Island Lost Cave Room 14<br>Five Island Meadow<br>Five Island Resort Gorgeous (reward)<br>Five Island Rocket Warehouse ×2<br>Four Island ×2<br>Four Island Icefall Cave 1F<br>Four Island Icefall Cave B1F<br>Fuchsia City Warden's House<br>Mt. Ember Exterior ×2<br>Mt. Moon 1F<br>One Island Kindle Road<br>Pokémon Mansion 3F (hidden)<br>Pokémon Tower 6F<br>Rocket Hideout B3F<br>Route 12 (hidden)<br>Route 17 (hidden)<br>Route 6 (hidden)<br>Route 9 (hidden)<br>Silph Co. 10F<br>Six Island Ruin Valley ×3<br>Six Island Water Path<br>Three Island<br>Three Island Berry Forest ×2<br>Two Island Cape Brink (hidden)<br>Victory Road 1F<br>Victory Road 2F<br>Victory Road 3F | — |
| PP Up | Celadon City (hidden)<br>Rocket Hideout B1F (hidden)<br>Route 13 (hidden)<br>Route 17 (hidden)<br>Silph Co. 5F (hidden) | Cerulean City House 5 (Berry Powder exchange)<br>Lavender Town Mart |
| Zinc | Artisan Cave B1F (hidden)<br>Route 14 (hidden)<br>Silph Co. 11F<br>Silph Co. 7F (hidden)<br>Trainer Tower (prize) | Battle Frontier Exchange Service Corner (Battle Points)<br>Battle Frontier Mart<br>Celadon City Dept. Store 5F<br>Cerulean City House 5 (Berry Powder exchange) |
| PP Max | Celadon City<br>Cerulean Cave 1F<br>Five Island Meadow<br>Pokémon Mansion 3F<br>Power Plant<br>Six Island Outcast Island<br>Three Island (hidden)<br>Three Island Berry Forest<br>Two Island Cape Brink (hidden)<br>Victory Road 2F | Celadon City Game Corner Prize Room (coins)<br>Cinnabar Island Mart<br>Four Island Mart<br>Fuchsia City Mart<br>Indigo Plateau Pokémon Center 1F (mart)<br>Seven Island Mart<br>Six Island Mart<br>Three Island Mart |
| Root Fossil | — | Celadon City Game Corner Prize Room (coins) |
| Claw Fossil | — | Celadon City Game Corner Prize Room (coins) |
| Bicycle | Cerulean City Bike Shop (gift) | — |
| Exp. Share V2 | Route 4 Pokémon Center 1F (gift) | — |
| Flashlight | Route 2 East Building (gift) | — |
| Chainsaw | S.S. Anne Captain's Office (gift) | — |
| Flight Pass | Route 16 House (gift) | — |
| Exoskeleton | Fuchsia City Warden's House (gift) | — |
| Kyogre Boat | Safari Zone Secret House (gift) | — |
| Iron Gloves | One Island Kindle Road Ember Spa (gift) | — |
| Aqua Ascender | Four Island Icefall Cave 1F | — |
| Exp. Booster | Route 15 West Entrance 2F (gift) | — |
| Frontier Pass | Two Island House (gift) | — |
| Tool Case | Automatic with the first field tool obtained (Flashlight, Chainsaw, Flight Pass...) | — |
| Platinum Coin | Six Island House (gift) | — |

## TMs

Mart stock in Viridian, Pewter, Cerulean, and Vermilion is also tracked in [`available-tms.md`](available-tms.md) and [`missing-tms.md`](missing-tms.md).

| Item | Overworld locations | Buying locations |
|------|---------------------|------------------|
| TM01 | — | Pewter City Mart |
| TM02 | Cerulean Cave 1F<br>Pokémon Mansion 2F<br>Route 25<br>Victory Road 1F | Celadon City Dept. Store 2F |
| TM03 | Cerulean City Gym (gift) | Pewter City Mart |
| TM04 | Saffron City Gym (gift) | Viridian City Mart |
| TM05 | — | Viridian City Mart |
| TM06 | Fuchsia City Gym (gift) | Viridian City Mart |
| TM07 | — | Viridian City Mart |
| TM08 | Silph Co. 7F | Viridian City Mart |
| TM09 | — | Viridian City Mart |
| TM10 | — | Viridian City Mart |
| TM11 | — | Pewter City Mart |
| TM12 | — | Viridian City Mart |
| TM13 | Cerulean Cave 1F<br>Pokémon Mansion 1F<br>Route 11 | Celadon City Dept. Store 2F |
| TM14 | Pokémon Mansion B1F<br>Seafoam Islands B1F | Vermilion City Mart |
| TM15 | — | Cerulean City Mart |
| TM16 | Celadon City Dept. Store Roof (gift for a drink) | Pewter City Mart |
| TM17 | — | Viridian City Mart |
| TM18 | — | Pewter City Mart |
| TM19 | Celadon City Gym (gift) | Pewter City Mart |
| TM20 | Celadon City Dept. Store Roof (gift for a drink) | Viridian City Mart |
| TM21 | — | Viridian City Mart |
| TM22 | Pokémon Mansion B1F | Vermilion City Mart |
| TM23 | — | Cerulean City Mart |
| TM24 | Cerulean Cave 2F<br>Pokémon Mansion 1F<br>Power Plant<br>Silph Co. 10F | Celadon City Dept. Store 2F |
| TM25 | Power Plant<br>Route 24<br>Seafoam Islands B4F | Vermilion City Mart |
| TM26 | Cerulean Cave 2F<br>Pokémon Mansion 2F<br>Rock Tunnel B1F<br>Route 11<br>Viridian City Gym (gift) | Celadon City Dept. Store 2F |
| TM27 | Route 12 North Entrance 2F (gift) | Viridian City Mart |
| TM28 | Cerulean City (gift) | Pewter City Mart |
| TM29 | Cerulean Cave 2F<br>Rock Tunnel B1F<br>Saffron City Mr. Psychic's House (gift) | Celadon City Dept. Store 2F |
| TM30 | Cerulean Cave B1F | Celadon City Dept. Store 2F |
| TM31 | — | Cerulean City Mart |
| TM32 | — | Viridian City Mart |
| TM33 | Celadon City Dept. Store Roof (gift for a drink) | Pewter City Mart |
| TM34 | Vermilion City Gym (gift) | Pewter City Mart |
| TM35 | Cerulean Cave B1F<br>One Island Kindle Road<br>Pokémon Mansion 1F<br>Route 11 | Celadon City Dept. Store 2F |
| TM36 | Five Island Rocket Warehouse | Celadon City Dept. Store 2F |
| TM37 | Victory Road 2F | Pewter City Mart |
| TM38 | Cinnabar Island Gym (gift)<br>Seafoam Islands B2F | Vermilion City Mart |
| TM39 | Pewter City Gym (gift) | Pewter City Mart |
| TM40 | — | Pewter City Mart |
| TM41 | — | Viridian City Mart |
| TM42 | Five Island Memorial Pillar (gift) | Cerulean City Mart |
| TM43 | — | Cerulean City Mart |
| TM44 | — | Pewter City Mart |
| TM45 | — | Viridian City Mart |
| TM46 | — | Viridian City Mart |
| TM47 | — | Cerulean City Mart |
| TM48 | Route 12 | Pewter City Mart |
| TM49 | — | Viridian City Mart |
| TM50 | Mt. Ember Exterior<br>Victory Road 3F | Celadon City Dept. Store 2F |
| TM51 | — | Cerulean City Mart |
| TM52 | — | Cerulean City Mart |
| TM53 | Rock Tunnel 1F | Celadon City Dept. Store 2F |
| TM54 | — | Celadon City Dept. Store 2F |
| TM55 | — | Cerulean City Mart |
| TM56 | — | Cerulean City Mart |
| TM57 | — | Celadon City Dept. Store 2F |
| TM58 | — | Cerulean City Mart |
