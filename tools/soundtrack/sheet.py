"""Drygulch soundtrack cue sheet: which recording plays where, how it is cut, and who made it.

The originals are not kept in this repo. To rebuild, download each one from the link in the README
into the folder layout below, then run:  build_music.py <outdir> 2  &&  install_music.py <outdir> <repo>
"""
import os
DL = os.environ.get('DG_MUSIC_SRC', 'soundtrack_src')
KM = ('Kevin MacLeod', 'CC BY 4.0', 'https://incompetech.com')
JS = ('Jason Shaw', 'CC BY 4.0', 'https://audionautix.com')
HC = ('Harvey Carman', 'CC BY 4.0', 'https://composercarman.itch.io/wild-west-music')
JL = ('Josh Lim', 'CC BY 4.0', 'https://joshjameslim.itch.io/outlaw-loops')
OGA = 'https://opengameart.org/content/'


def inc(slug):
    return f'{DL}/inc/{slug}/track.mp3'


def an(slug):
    return f'{DL}/an/{slug}/track.mp3'


def oga(d, ext):
    return f'{DL}/oga/{d}/track.{ext}'


EV = ('Elyvilon', 'CC BY 4.0', OGA + 'frosty-winter-holiday-comfy-storybook-theme-music-full-moon-over-yuletide-eve')


# id, source file, title, (artist, licence, url), options
# options: start, len (None = to the natural end), loop (seamless, untouched), fin, fout, mono, lufs, q
T = [
    # ---------------------------------------------------------------- menus and story
    ('title', f'{DL}/oga/spaghetti_western_spagetti_western/track.ogg', 'Spaghetti Western', ('Spring Spring', 'CC0', OGA + 'spaghetti-western'), dict(loop=True, lufs=-15)),
    ('intro', inc('pennsylvania_rose'), 'Pennsylvania Rose', KM, dict(lufs=-17)),
    ('ending', inc('crossing_the_divide'), 'Crossing the Divide', KM, dict(start=70, fin=3.0, lufs=-17)),
    ('death', f'{DL}/oga/wild_west_music_game_over_theme/x/The Failure of a Cowboy.wav', 'The Failure of a Cowboy', ('Umplix', 'CC0', OGA + 'wild-west-music'), dict(lufs=-17.5)),
    # ---------------------------------------------------------------- open country by day
    ('fr1', inc('fireflies_and_stardust'), 'Fireflies and Stardust', KM, dict(len=74, lufs=-18.5)),
    ('fr2', f'{DL}/jl/rambling_154_bpm_loop/track.flac', 'Rambling', JL, dict(start=49.87, fin=1.5, endfade=3.5, lufs=-18.5)),
    ('fr3', inc('bama_country'), 'Bama Country', KM, dict(len=73, lufs=-18.5)),
    ('hl1', inc('still_pickin'), 'Still Pickin', KM, dict(len=73, lufs=-18.5)),
    ('hl2', an('boxcar_rag'), 'Boxcar Rag', JS, dict(len=72, lufs=-18.5)),
    ('ds1', f'{DL}/jl/another_dust_lullaby_122_bpm_loop/track.flac', 'Another Dust Lullaby', JL, dict(len=78.69, snap=0, fout=4.0, lufs=-19)),
    ('ds2', f'{DL}/oga/desert_settlement_desert_settlement/track.mp3', 'Desert Settlement', ('vitalezzz', 'CC0', OGA + 'desert-settlement'), dict(start=17, len=78, fin=2.5, lufs=-19)),
    ('so1', inc('laid_back_guitars'), 'Laid Back Guitars', KM, dict(len=74, lufs=-18.5)),
    ('so2', inc('sardana'), 'Sardana', KM, dict(len=74, lufs=-19, mono=True)),
    ('bd1', inc('smoking_gun'), 'Smoking Gun', KM, dict(len=78, lufs=-18.5)),
    ('bd2', f'{DL}/jl/slide_126_bpm_loop/track.flac', 'Slide', JL, dict(len=76.19, snap=0, fout=4.0, lufs=-18.5)),
    ('mesa', f'{DL}/oga/spaghetti_western_theme_orchestral_western/track.mp3', 'Spaghetti Western Theme', ('linxiaoma', 'CC BY 4.0', OGA + 'spaghetti-western-theme-orchestral'), dict(len=68, lufs=-18)),
    # ---------------------------------------------------------------- night
    ('n1', inc('anamalie'), 'Anamalie', KM, dict(len=76, lufs=-20)),
    ('n2', f'{DL}/oga/lakevale_drive_lakevale_drive_ogg_vorbis/x/13 - Porch Light.ogg', 'Porch Light', ('Matthew C. Wright', 'CC BY 4.0', 'https://matthewcwright.com/album/lakevale-drive/'), dict(len=76, lufs=-20.5, mono=True)),
    ('n3', f'{DL}/oga/lakevale_drive_lakevale_drive_ogg_vorbis/x/05 - Eastern Wind.ogg', 'Eastern Wind', ('Matthew C. Wright', 'CC BY 4.0', 'https://matthewcwright.com/album/lakevale-drive/'), dict(len=74, lufs=-20.5, mono=True)),
    # ---------------------------------------------------------------- towns
    ('t_dry', f'{DL}/hc/slinger_swagger_loop/track.ogg', 'Slinger Swagger', HC, dict(loop=True, lufs=-18)),
    ('t_cop', f'{DL}/hc/whiskey_barn_dance_loop/track.ogg', 'Whiskey Barn Dance', HC, dict(len=78, lufs=-18)),
    ('t_san', inc('del_rio_bravo'), 'Del Rio Bravo', KM, dict(len=76, lufs=-18)),
    ('t_per', inc('southern_gothic'), 'Southern Gothic', KM, dict(len=78, lufs=-18)),
    ('t_fort1', f'{DL}/ia/garryowen_usaf/track.mp3', 'Garryowen', ('U.S. Air Force Heritage of America Band', 'Public domain', 'https://archive.org/details/Garryowen'), dict(lufs=-18)),
    ('t_fort2', inc('fife_and_drum'), 'Fife and Drum', KM, dict(lufs=-18.5)),
    # ---------------------------------------------------------------- indoors
    ('sal1', inc('maple_leaf_rag'), 'Maple Leaf Rag (Scott Joplin, 1899)', KM, dict(len=72, lufs=-19, mono=True)),
    ('sal2', inc('the_entertainer'), 'The Entertainer (Scott Joplin, 1902)', KM, dict(len=72, lufs=-19, mono=True)),
    ('sal_p', inc('five_card_shuffle'), 'Five Card Shuffle', KM, dict(len=70, lufs=-19, mono=True)),
    ('cantina', an('south_of_the_border'), 'South of the Border', JS, dict(lufs=-18.5)),
    ('church', inc('amazing_grace_2011'), 'Amazing Grace 2011', KM, dict(len=74, lufs=-20)),
    ('mission', inc('agnus_dei_x'), 'Agnus Dei X', KM, dict(lufs=-20)),
    # ---------------------------------------------------------------- places
    ('ghost', f'{DL}/oga/ghost_town_ghost_town/track.ogg', 'Ghost Town', ('Tausdei', 'CC BY 4.0', OGA + 'ghost-town'), dict(len=80, lufs=-19.5)),
    ('oasis', inc('morning'), 'Morning', KM, dict(len=72, lufs=-19.5)),
    ('ranch', inc('clear_air'), 'Clear Air', KM, dict(len=72, lufs=-19.5)),
    ('camp', f'{DL}/oga/a_small_fire_will_do_calming_loop_a_small_fire_will_do/track.wav', 'A Small Fire Will Do', ('Trex0n', 'CC0', OGA + 'a-small-fire-will-do-calming-loop'), dict(loop=True, lufs=-20.5)),
    ('outlaw', f'{DL}/jl/slinger_163_bpm_loop/track.flac', 'Slinger', JL, dict(len=70.67, snap=0, fout=4.0, lufs=-19)),
    ('roost', f'{DL}/jl/summoner_124_bpm_loop/track.flac', 'Summoner', JL, dict(len=77.42, snap=0, fout=4.0, lufs=-18.5)),
    # ---------------------------------------------------------------- trouble
    ('fight1', f'{DL}/jl/end_of_the_rope_c_172_bpm_loop/track.flac', 'End of the Rope', JL, dict(loop=True, lufs=-16)),
    ('fight2', f'{DL}/oga/showdown_showdown_prelude/track.mp3', 'Showdown (prelude)', ('el-corleo', 'CC BY 3.0', OGA + 'showdown'), dict(endfade=2.5, lufs=-16)),
    ('fight3', f'{DL}/hc/fetlocks_in_the_wind/track.ogg', 'Fetlocks in the Wind', HC, dict(lufs=-16.5)),
    ('want1', inc('hot_pursuit'), 'Hot Pursuit', KM, dict(len=76, lufs=-16.5)),
    ('want2', f'{DL}/hc/we_ride_at_dawn_loop/track.ogg', 'We Ride at Dawn!', HC, dict(loop=True, lufs=-16.5)),
    ('hunted', f'{DL}/hc/too_late_to_save_the_town/track.ogg', 'Too Late to Save the Town', HC, dict(lufs=-16)),
    ('hunted2', inc('mistake_the_getaway'), 'Mistake the Getaway', KM, dict(len=64, lufs=-16)),
    ('heist', f'{DL}/jl/barrel_in_my_back_140_bpm_loop/track.flac', 'Barrel in My Back', JL, dict(loop=True, lufs=-17)),
    ('boss1', f'{DL}/oga/showdown_showdown_battle/track.mp3', 'Showdown', ('el-corleo', 'CC BY 3.0', OGA + 'showdown'), dict(loop=True, pad_to=70.875, lufs=-15.5)),  # 180 beats at 152.38 BPM
    ('boss2', inc('clenched_teeth'), 'Clenched Teeth', KM, dict(lufs=-15.5)),
    ('final', f'{DL}/hc/confronting_the_man_in_black/track.ogg', 'Confronting the Man in Black', HC, dict(start=44, fin=1.5, lufs=-15.5)),
    ('duel', f'{DL}/oga/western_western/track.mp3', 'Western', ('shalpin', 'CC BY 3.0', OGA + 'western'), dict(lufs=-17.5)),
    ('rodeo', an('hoedown'), 'Hoedown', JS, dict(len=64, lufs=-17)),
    # ---------------------------------------------------------------- stings
    ('st_win', f'{DL}/oga/wild_west_stinger_1_wildweststinger/track.ogg', 'Wild West Stinger 1', ('Kresiek The Furry', 'CC0', OGA + 'wild-west-stinger-1'), dict(lufs=-16.5)),
    ('st_bugle', inc('first_call'), 'First Call', KM, dict(lufs=-18, mono=True)),
    # ---------------------------------------------------------------- 1.16.1: Overland, the winter
    ('w_vale1', oga('appalachian_sunrise_appalachiansunrise_s2', 'mp3'), 'Appalachian Sunrise', ('hencefox', 'CC BY 3.0', OGA + 'appalachian-sunrise'), dict(len=78, lufs=-19, q=1)),
    ('w_vale2', inc('cattails'), 'Cattails', KM, dict(len=76, lufs=-19, q=1)),
    ('w_vale3', oga('elyvilon_07_treats_for_the_julboc', 'mp3'), 'Treats for the Julbock', EV, dict(len=76, lufs=-19, q=1)),
    ('w_taiga1', oga('tundra_biome_tundra_biome_sketch', 'mp3'), 'Tundra Biome', ('joeBaxterWebb', 'CC BY 4.0', OGA + 'tundra-biome'), dict(len=78, lufs=-19, q=1)),
    ('w_taiga2', oga('at_home_orchestral_cinematic_calm', 'wav'), 'At Home', ('Ted Kerr (Wolfgang_)', 'CC0', OGA + 'at-home-orchestral'), dict(lufs=-19.5, q=1)),
    ('w_taiga3', inc('adeste_fideles_waltz'), 'Adeste Fideles Waltz', KM, dict(len=76, lufs=-19.5, q=1)),
    ('w_snow1', inc('frost_waltz'), 'Frost Waltz', KM, dict(len=78, lufs=-19.5, q=1)),
    ('w_snow2', inc('fairytale_waltz'), 'Fairytale Waltz', KM, dict(lufs=-19.5, q=1)),
    ('w_snow3', inc('enchanted_valley'), 'Enchanted Valley', KM, dict(len=76, lufs=-19.5, q=1)),
    ('w_ice1', inc('frozen_star'), 'Frozen Star', KM, dict(len=78, lufs=-20, q=1)),
    ('w_ice2', oga('kingdom_of_icereach_kingdom_of_icereach', 'ogg'), 'Kingdom of Icereach', ('Tsorthan Grove', 'CC0', OGA + 'kingdom-of-icereach'), dict(len=80, lufs=-20, mono=True, q=1)),
    ('w_ice3', inc('frost_waltz_alternate'), 'Frost Waltz (Alternate)', KM, dict(len=78, lufs=-20, q=1)),
    ('w_n1', inc('winter_chimes'), 'Winter Chimes', KM, dict(len=78, lufs=-20.5, mono=True, q=1)),
    ('w_n2', oga('christmas_eve_celeste_version_christmas_eve_07_just_celeste', 'ogg'), 'Christmas Eve (celeste)', ('Michael Spect', 'CC BY 3.0', OGA + 'christmas-eve-celeste-version'), dict(lufs=-20.5, mono=True, q=1)),
    ('w_n3', inc('jingle_bells_calm'), 'Jingle Bells (Calm)', KM, dict(len=78, lufs=-20.5, mono=True, q=1)),
    ('w_storm1', oga('a_blizzard_for_two_a_blizzard_for_two', 'wav'), 'A Blizzard For Two', ('Tsorthan Grove', 'CC0', OGA + 'a-blizzard-for-two'), dict(lufs=-19.5, mono=True, q=1)),
    ('w_storm2', oga('long_winter_long_winter', 'mp3'), 'Long Winter', ('Indieteur', 'CC0', OGA + 'long-winter'), dict(len=78, lufs=-19.5, mono=True, q=1)),
    ('w_storm3', inc('night_vigil'), 'Night Vigil', KM, dict(len=78, lufs=-19.5, mono=True, q=1)),
    ('w_town1', oga('snowland_town_snowland_1', 'mp3'), 'Snowland', ('Matthew Pablo', 'CC BY 3.0', OGA + 'snowland-town'), dict(len=80, lufs=-18.5, q=1)),
    ('w_town2', oga('snowy_village_snowy_village_3', 'ogg'), 'Snowy Village', ('Louswan', 'CC BY 3.0', OGA + 'snowy-village'), dict(len=80, lufs=-18.5, q=1)),
    ('w_town3', oga('wintery_loop_wintery_loop', 'wav'), 'Wintery Loop', ('Emma_MA', 'CC0', OGA + 'wintery-loop'), dict(lufs=-18.5, q=1)),
    ('w_big1', oga('morning_frost_rpg_orchestral_essentials_village_music_morning_frost_mp3', 'mp3'), 'Morning Frost', ('Jonathan Shaw', 'CC BY 3.0', OGA + 'morning-frost-rpg-orchestral-essentials-village-music'), dict(len=80, lufs=-18.5, q=1)),
    ('w_big2', oga('elyvilon_08_the_lady_of_greene_sl', 'mp3'), 'The Lady of Greene Sleeves', EV, dict(len=78, lufs=-18.5, q=1)),
    ('w_boom1', inc('nouvelle_noel'), 'Nouvelle Noel', KM, dict(len=76, lufs=-18, q=1)),
    ('w_boom2', inc('deck_the_halls_b'), 'Deck the Halls B', KM, dict(len=72, lufs=-18, q=1)),
    ('w_boom3', oga('elyvilon_02_tonttu', 'mp3'), 'Tonttu', EV, dict(len=76, lufs=-18, q=1)),
    ('w_lawl1', inc('miri_s_magic_dance'), "Miri's Magic Dance", KM, dict(lufs=-18.5, mono=True, q=1)),
    ('w_lawl2', inc('duet_musette'), 'Duet Musette', KM, dict(len=76, lufs=-18.5, mono=True, q=1)),
    ('w_fort1', oga('a_misty_winter_morning_viktor_kraus_a_misty_winter_morning', 'wav'), 'A misty Winter Morning', ('Viktor Kraus', 'CC BY 3.0', OGA + 'a-misty-winter-morning'), dict(len=80, lufs=-18, q=1)),
    ('w_fort2', inc('longing_and_concern'), 'Longing and Concern', KM, dict(lufs=-18.5, q=1)),
    ('w_sal1', inc('galway'), 'Galway', KM, dict(len=72, lufs=-19, mono=True, q=1)),
    ('w_sal2', oga('elyvilon_03_pat_a_pan', 'mp3'), 'Pat-a-pan', EV, dict(len=72, lufs=-19, mono=True, q=1)),
    ('w_sal3', inc('hillbilly_swing'), 'Hillbilly Swing', KM, dict(len=72, lufs=-19, mono=True, q=1)),
    ('w_salp1', inc('achaidh_cheide'), 'Achaidh Cheide', KM, dict(len=72, lufs=-19, mono=True, q=1)),
    ('w_salp2', inc('celtic_impulse'), 'Celtic Impulse', KM, dict(len=72, lufs=-19, mono=True, q=1)),
    ('w_church1', inc('it_came_upon_a_midnight_clear'), 'It Came Upon a Midnight Clear', KM, dict(len=76, lufs=-20, mono=True, q=1)),
    ('w_church2', oga('snowy_winters_night_chillwinterloopable', 'wav'), "Snowy Winter's Night", ('Ted Kerr (Wolfgang_)', 'CC BY 3.0', OGA + 'snowy-winters-night'), dict(len=80, lufs=-20, mono=True, q=1)),
    ('w_camp1', oga('snowy_cozyness_calm_pianoguitar_a_warm_fireplace', 'ogg'), 'A Warm Fireplace', ('MouthlessGames', 'CC BY 3.0', OGA + 'snowy-cozyness-calm-pianoguitar'), dict(lufs=-20.5, mono=True, q=1)),
    ('w_camp2', inc('midnight_tale'), 'Midnight Tale', KM, dict(len=76, lufs=-20.5, mono=True, q=1)),
    ('w_camp3', oga('snowy_cozyness_calm_pianoguitar_i_never_came_home_again', 'ogg'), 'I Never Came Home Again', ('MouthlessGames', 'CC BY 3.0', OGA + 'snowy-cozyness-calm-pianoguitar'), dict(lufs=-20.5, mono=True, q=1)),
    ('w_ghost1', inc('ghost_processional'), 'Ghost Processional', KM, dict(lufs=-19.5, mono=True, q=1)),
    ('w_ghost2', oga('a_cold_wind_a_cold_wind', 'wav'), 'A Cold Wind', ('Umplix', 'CC0', OGA + 'a-cold-wind'), dict(lufs=-19.5, mono=True, q=1)),
    ('w_ghost3', inc('darkest_child'), 'Darkest Child', KM, dict(len=76, lufs=-19.5, mono=True, q=1)),
    ('w_outlaw1', inc('mysterioso_march'), 'Mysterioso March', KM, dict(len=76, lufs=-19, q=1)),
    ('w_outlaw2', oga('cold_sanctuary_rpg_orchestral_essentials_dungeon_music_cold_sanctuary_mp3', 'mp3'), 'Cold Sanctuary', ('Jonathan Shaw', 'CC BY 3.0', OGA + 'cold-sanctuary-rpg-orchestral-essentials-dungeon-music'), dict(len=80, lufs=-19, q=1)),
    ('w_fight1', oga('battle_in_the_winter_battle_in_the_winter', 'mp3'), 'Battle in the Winter', ('jobromedia', 'CC BY 3.0', OGA + 'battle-in-the-winter'), dict(len=76, lufs=-16, q=1)),
    ('w_fight2', inc('minima'), 'Minima', KM, dict(len=72, lufs=-16, q=1)),
    ('w_want1', inc('the_snow_queen'), 'The Snow Queen', KM, dict(len=76, lufs=-16.5, q=1)),
    ('w_want2', inc('moonlight_hall'), 'Moonlight Hall', KM, dict(len=72, lufs=-16.5, q=1)),
    ('w_hunt1', oga('when_snow_become_ashes_when_snow_become_ashes', 'ogg'), 'When Snow Become Ashes', ('Alexandr Zhelanov', 'CC BY 4.0', OGA + 'when-snow-become-ashes'), dict(len=76, lufs=-16, q=1)),
    ('w_hunt2', inc('the_ice_giants'), 'The Ice Giants', KM, dict(lufs=-16, q=1)),
]
