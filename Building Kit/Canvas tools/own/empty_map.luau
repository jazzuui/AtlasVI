-- The empty map 1.11.0: brings you to the middle of the open sea once the game has started, and keeps everything of Leonida's away: traffic, parked cars, trains, people and her little scenes.
-- (The icons and the fog of the big map are held back by AtlasVI Loader, ATLASVI_LOADER_BARE_MAP; pink smoke and flies by the plugin ClearAir.)
local MID = { x = @X@, y = @Y@, z = 1.5 }
local FOG_AREA = 0x36548962
local n = vise.native.call
local function try(name, sig, ...)
    local r = table.pack(pcall(n, name, sig, ...))
    if r[1] then return table.unpack(r, 2, r.n) end
    return nil
end
local STILL = {
    "VEHICLE::SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME", "VEHICLE::_SET_VEHICLE_DENSITY_MULTIPLIER_ON_ROADS_THIS_FRAME",
    "VEHICLE::SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME", "VEHICLE::SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME",
    "PED::SET_PED_DENSITY_MULTIPLIER_THIS_FRAME", "PED::SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME",
}
local function nobody()
    try("VEHICLE::SET_ALL_VEHICLE_GENERATORS_ACTIVE_IN_AREA", "v3,v3,b->", -20000.0, -20000.0, -1000.0, 20000.0, 20000.0, 4000.0, false) -- parked cars
    try("VEHICLE::SET_RANDOM_TRAINS", "b->", false)
    try("VEHICLE::DELETE_ALL_TRAINS", "->")
    for kind = 0, 3 do
        try("POPULATION::_ENABLE_AMBIENT_POPULATION_TYPE", "b,i32->", false, kind)
        try("POPULATION::_CLEAR_ALL_AMBIENT_POPULATION_OF_TYPE", "i32->", kind)
    end
    try("POPULATION::_SET_AMBIENT_POPULATION_SUBTYPES_ENABLED", "b,i32->", false, 7)
    try("VEHICLE::_CLEAR_AMBIENT_VEHICLE_POPULATION", "->")
    try("PED::_CLEAR_ALL_PED_POPULATION", "b,b,b->", true, true, true)
end
-- The cars the save remembers (the player's own, parked) are made by the game itself as soon as one comes near their old places, and so are the buses on Leonida's lines.
-- A vehicle that turns up more than 60 m away from the player is put out of the world's reach; one that the player's own menu makes stands right beside them and stays.
local seen: { [string]: boolean } = {}
local put_away = 0
-- AtlasVI Loader names every new vehicle, near or far ("atlasvi:cars", handles as hex digits), but not those on an allowed place: roads and things made with
-- AtlasVI, listed in world\vehicles.txt beside this copy's own world. So nothing else may look for vehicles here.
local far: { string } = {}
vise.events.on("atlasvi:cars", function(p: any)
    if type(p) == "table" and type(p.list) == "string" then
        for h in string.gmatch(p.list, string.rep("%x", 32)) do
            table.insert(far, (string.gsub(h, "%x%x", function(d) return string.char(tonumber(d, 16) :: number) end)))
        end
    end
end)
-- A car the player has called and then left far behind is put away by the game and made again as they come back, while they are still far from it. The plugin ClearAir knows where each
-- called car stands or stood ("clearair:cars"): a new vehicle there is that car, and stays.
local called: { { x: number, y: number } } = {}
vise.events.on("clearair:cars", function(p: any)
    if type(p) ~= "table" or type(p.cars) ~= "table" then return end
    called = {}
    for _, c in p.cars do
        if type(c) == "table" and type(c.x) == "number" and type(c.y) == "number" then table.insert(called, { x = c.x, y = c.y }) end
    end
end)
local function is_called(x, y): boolean
    for _, c in called do
        if math.sqrt((x - c.x) ^ 2 + (y - c.y) ^ 2) < 20.0 then return true end
    end
    return false
end
-- The cars of the save, the one the character sat in among them, come out over open sea: without ground they sink, and the game says that they were destroyed.
-- So each is held where it is as soon as it is there, nothing can harm it, and it is put away high in the air, not into the sea.
local held: { [string]: boolean } = {}
local gone: { string } = {}
local function hold(car)
    if held[car] or not vise.native.handle_valid(car) then return end
    held[car] = true
    try("ENTITY::SET_ENTITY_INVINCIBLE", "h,b->", car, true)
    try("ENTITY::FREEZE_ENTITY_POSITION", "h,b->", car, true)
end
local function put(car, x, y, z)
    hold(car)
    try("ENTITY::SET_ENTITY_COORDS_NO_OFFSET", "h,v3,b,b,b,f32->", car, 17000.0 + 10.0 * (put_away % 40), 11900.0, 600.0, false, false, false, 0.0)
    try("ENTITY::FREEZE_ENTITY_POSITION", "h,b->", car, true)
    try("ENTITY::SET_ENTITY_VISIBLE", "h,b->", car, false)
    put_away += 1
    table.insert(gone, car)
    vise.log(string.format("empty map: a vehicle at (%.0f, %.0f, %.0f) put away", x, y, z or 0.0))
end
-- A car that was put away and is then called from a list stands beside the player again: it is given back as it was.
local function give_back(px, py)
    for i = #gone, 1, -1 do
        local car = gone[i]
        local x, y
        if vise.native.handle_valid(car) then x, y = try("ENTITY::GET_ENTITY_COORDS", "h,b->v3", car, true) end
        if not x or not y then
            table.remove(gone, i)
        elseif math.sqrt((x - px) ^ 2 + (y - py) ^ 2) < 60.0 then
            table.remove(gone, i)
            try("ENTITY::SET_ENTITY_VISIBLE", "h,b->", car, true)
            try("ENTITY::FREEZE_ENTITY_POSITION", "h,b->", car, false)
            try("ENTITY::SET_ENTITY_INVINCIBLE", "h,b->", car, false)
            vise.log("empty map: a car was called back")
        end
    end
end
local function look_at(car, px, py)
    if seen[car] or not vise.native.handle_valid(car) then return end
    local x, y, z = try("ENTITY::GET_ENTITY_COORDS", "h,b->v3", car, true)
    if x and y then
        seen[car] = true
        if math.sqrt((x - px) ^ 2 + (y - py) ^ 2) <= 60.0 then return end
        if is_called(x, y) then
            vise.log(string.format("empty map: a called car is back at (%.0f, %.0f, %.0f)", x, y, z or 0.0))
        else
            put(car, x, y, z)
        end
    end
end
local function sweep(px, py)
    local now = far
    far = {}
    for _, car in now do look_at(car, px, py) end
    give_back(px, py)
end
-- What the game paints for everything further away than 10 km is Leonida's old skyline and hills, whatever world is there, and at night her glow: held off.
local LOOKS: { [string]: number } = { far_clip = 40000.0, indirect_light_pollution_multiplier = 0.0, indirect_light_pollution_rt_bounce_multiplier = 0.0, indirect_light_pollution_bounce_multiplier = 0.0 }
local function looks(): number
    local held = 0
    for name, v in LOOKS do
        if try("VISE::_SET_TIMECYCLE_VAR_OVERRIDE", "u32,f32->b", vise.joaat(name), v) == true then held += 1 end
    end
    return held
end
local clock = 0.0
-- Where somebody has built land on the starting spot, the player is lifted out of it as soon as the ground answers: until the picture has been clear for three seconds. In open sea nothing answers.
local ground_buf, normal_buf = buffer.create(4), buffer.create(16)
local rising, rise_till, rise_clear, next_rise = false, 0.0, 0.0, 0.0
local function rise_soon()
    rising, rise_till, rise_clear, next_rise = true, clock + 40.0, 0.0, 0.0
end
local function rise(dt: number)
    if not rising then return end
    rise_clear = if try("CAMERA::IS_SCREEN_FADED_OUT", "->b") == false then rise_clear + dt else 0.0
    if rise_clear >= 3.0 or clock > rise_till then rising = false end
    local ped = try("PLAYER::PLAYER_PED_ID", "->h")
    if clock < next_rise or not ped or not vise.native.handle_valid(ped) then return end
    next_rise = clock + 0.25
    local x, y, z = try("ENTITY::GET_ENTITY_COORDS", "h,b->v3", ped, true)
    if not x or not y or not z or math.sqrt((x - MID.x) ^ 2 + (y - MID.y) ^ 2) > 500.0 then return end
    try("STREAMING::REQUEST_COLLISION_AT_COORD", "v3->", x, y, z)
    if try("MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD", "v3,buf,buf->b", x, y, 1000.0, ground_buf, normal_buf) ~= true then return end
    local g = buffer.readf32(ground_buf, 0)
    if g ~= g or g > 1000.0 or g + 1.0 <= MID.z or z >= g - 0.3 then return end
    try("ENTITY::SET_ENTITY_COORDS_NO_OFFSET", "h,v3,b,b,b,f32->", ped, x, y, g + 1.0, false, false, false, 0.0)
    vise.log(string.format("empty map: land at the starting spot, up to %.1f m", g + 1.0))
end
-- After the first long way (out of the car the save starts in) the camera can stay behind: then the sea round it is dark and without waves. A small step wakes it up.
local function camera_far(px, py): number
    local cx, cy = try("CAMERA::GET_FINAL_RENDERED_CAM_COORD", "->v3")
    if type(cx) ~= "number" or type(cy) ~= "number" then return 0.0 end
    return math.sqrt((cx - px) ^ 2 + (cy - py) ^ 2)
end
local steps, good, next_look, look_till = 0, 0, 0.0, 0.0
local function follow(ped, px, py)
    if good >= 3 or clock < next_look or clock > look_till or try("CAMERA::IS_SCREEN_FADED_OUT", "->b") ~= false then return end
    next_look = clock + 1.5
    local d = camera_far(px, py)
    if d > 15.0 and steps < 8 then
        steps += 1
        good = 0
        try("ENTITY::SET_ENTITY_COORDS_NO_OFFSET", "h,v3,b,b,b,f32->", ped, px + 40.0, py, MID.z, false, false, false, 0.0)
        rise_soon()
        try("CAMERA::_RESET_GAMEPLAY_CAM_HEADING_AND_PITCH", "->")
        vise.log(string.format("empty map: the camera was %.0f m behind, a small step (%d)", d, steps))
    elseif d <= 15.0 then
        good += 1 -- three times in a row: from then on it is left alone for good
        if good == 3 then vise.log(string.format("empty map: the camera is with you (%.0f m) after %d small steps", d, steps)) end
    end
end
local step, till, next_sweep, next_clear, next_looks = "wait", 0.0, 0.0, 0.0, 0.0
local function to_start(ped)
    try("TASK::CLEAR_PED_TASKS_IMMEDIATELY", "h,b,b->", ped, true, true)
    try("ENTITY::SET_ENTITY_COORDS_NO_OFFSET", "h,v3,b,b,b,f32->", ped, MID.x, MID.y, MID.z, false, false, false, 0.0)
    rise_soon()
end
-- After dying the game wakes the player where a hospital of the old land stood, somewhere in the sea, behind a black picture. They go back to the starting spot in the moment
-- the picture comes back (a jump in the dark is undone by the game, or leaves its camera behind), and once more if the game moves them after that.
local life, life_till, next_back, clear_for, went = "alive", 0.0, 0.0, 0.0, 0
local function wake(dt: number)
    local ped = try("PLAYER::PLAYER_PED_ID", "->h")
    if not ped or not vise.native.handle_valid(ped) then return end
    local dead = try("ENTITY::IS_ENTITY_DEAD", "h->b", ped)
    if dead == true then
        life = "dead"
        return
    end
    if life == "alive" or dead == nil then return end
    if life == "dead" then
        life, life_till, next_back, clear_for, went = "back", clock + 120.0, 0.0, 0.0, 0
    end
    local black = try("CAMERA::IS_SCREEN_FADED_OUT", "->b") ~= false
    if black and went == 0 and clock <= life_till then return end
    local x, y = try("ENTITY::GET_ENTITY_COORDS", "h,b->v3", ped, true)
    if not x or not y then return end
    local away = math.sqrt((x - MID.x) ^ 2 + (y - MID.y) ^ 2)
    if away > 30.0 and clock >= next_back then -- wherever the game lets them wake up, also close by
        next_back, clear_for = clock + 1.0, 0.0
        went += 1
        to_start(ped)
        vise.log(string.format("empty map: awake again at (%.0f, %.0f), back to the starting spot", x, y))
        good, steps, next_look, look_till = 0, 0, clock + 1.5, clock + 60.0 -- the camera may stay behind again
    end
    clear_for = if black then 0.0 else clear_for + dt
    if clear_for >= 3.0 or clock > life_till or went >= 20 then life = "alive" end
end
-- The words on the black picture on the way to the starting spot, on arrival and after dying, so that nobody thinks the game hangs. The picture stays black under them until the
-- camera has followed: after a long way it stays behind for some seconds and shows an empty sea.
local WORDS = "Relocating character to spawn..."
local covered, cover_till, near_for, arriving, beats = false, 0.0, 0, false, 0
-- A big map has a second folder of loose files, which AtlasVI's Loader signs in once the game runs. The black picture stays up until all of them are in: the Loader says how many
-- are left (event "atlasvi:more" {left, all}, twice a second). Should it fall silent for 20 s, nobody waits any longer.
local files_left, files_all, files_heard = 0, 0, -1000.0
vise.events.on("atlasvi:more", function(p: any)
    if type(p) ~= "table" then return end
    files_left, files_all, files_heard = tonumber(p.left) or 0, tonumber(p.all) or 0, clock
end)
local function cover(on) -- AtlasVI's line in the corner stays away while the words are up
    if on ~= covered then pcall(vise.events.emit, "atlasvi:covered", { on = on }) end
    covered = on
end
local function arrive()
    cover(true)
    arriving, cover_till, near_for = true, clock + 60.0, 0
    vise.log("empty map: the words are up for the arrival")
end
local function words()
    beats += 1
    if life == "alive" and not covered then return end
    if try("CAMERA::IS_SCREEN_FADED_OUT", "->b") == true then
        if life ~= "alive" then
            if not covered then vise.log("empty map: the words on the black picture are up") end
            cover(true)
            cover_till = clock + 25.0
        end
        near_for = 0
        return
    end
    if not covered or life == "dead" or step == "soon" then return end
    local ped = try("PLAYER::PLAYER_PED_ID", "->h")
    local x, y
    if ped and vise.native.handle_valid(ped) then x, y = try("ENTITY::GET_ENTITY_COORDS", "h,b->v3", ped, true) end
    near_for = if x and y and camera_far(x, y) <= 15.0 then near_for + 1 else 0
    local signing = files_left > 0 and clock - files_heard < 20.0 -- the map's files are still being signed in
    if signing then cover_till = math.max(cover_till, clock + 5.0) end
    if (near_for >= 5 and not signing) or clock > cover_till then
        cover(false)
        vise.log((if arriving then "empty map: the arrival is over" else "empty map: the words are gone") .. (if near_for >= 5 then "" else ", the camera did not come"))
        arriving = false
    end
end
if type(vise.ui) == "table" and type(vise.ui.on_hud) == "function" then
    local shown, last, still = 0.0, 0, 0
    vise.ui.on_hud(function()
        still = if beats == last then still + 1 else 0 -- while the big map or the pause menu is open this script stands still: nothing may lie over them
        last = beats
        local up = covered and still < 120
        shown = if up and arriving then 1.0 else math.clamp(shown + (if up then 0.05 else -0.05), 0.0, 1.0)
        if shown <= 0.0 then return end
        local ok, w, h = pcall(vise.ui.viewport_size)
        if not ok or type(w) ~= "number" or type(h) ~= "number" or w < 100 then w, h = 2560, 1440 end
        pcall(vise.ui.draw_rect, 0, 0, w, h, 0.0, 0.0, 0.0, shown, 0.0)
        local at, drew = pcall(vise.ui.draw_text_px, w * 0.5, h * 0.5, WORDS, math.floor(h * 0.045), 1.0, 1.0, 1.0, shown, 1, 1)
        if not at or drew ~= true then pcall(vise.ui.draw_text, w * 0.5 - #WORDS * 4.5, h * 0.5, WORDS, 1.0, 1.0, 1.0, shown) end
        if files_left > 0 and files_all > 0 and clock - files_heard < 20.0 then
            local more = string.format("Loading the map: %d %%", math.floor(100 * (files_all - files_left) / files_all))
            pcall(vise.ui.draw_text_px, w * 0.5, h * 0.57, more, math.floor(h * 0.028), 1.0, 1.0, 1.0, shown * 0.8, 1, 1)
        end
    end)
end
vise.on_tick(function()
    local dt = try("MISC::GET_FRAME_TIME", "->f32") or 0.0
    clock += dt
    for _, name in STILL do try(name, "f32->", 0.0) end
    try("VEHICLE::SET_DISABLE_RANDOM_TRAINS_THIS_FRAME", "b->", true)
    if (step == "sea" or step == "done") and clock >= next_looks then
        next_looks = clock + 10.0
        looks()
    end
    if (step == "sea" or step == "done") and clock >= next_sweep then
        next_sweep = clock + 0.5
        local me = try("PLAYER::PLAYER_PED_ID", "->h")
        if me and vise.native.handle_valid(me) then
            local px, py = try("ENTITY::GET_ENTITY_COORDS", "h,b->v3", me, true)
            if px and py then
                sweep(px, py)
                follow(me, px, py)
            end
        end
        if clock >= next_clear then
            next_clear = clock + 3.0
            try("VEHICLE::_CLEAR_AMBIENT_VEHICLE_POPULATION", "->")
        end
    end
    if step == "sea" or step == "done" then
        wake(dt)
        rise(dt)
    end
    words()
    if step == "wait" or step == "soon" then
        for _, car in far do hold(car) end
    end
    if step == "done" then return end
    if step == "sea" then
        if clock >= till then
            nobody() -- once more, for what was still on its way
            try("MAP::_SET_MINIMAP_FOW_SHOULD_UPDATE", "b,u32->", false, FOG_AREA) -- the fog is open everywhere by now; it stays as it is
            step = "done"
        end
        return
    end
    local ped = try("PLAYER::PLAYER_PED_ID", "->h")
    if not ped or not vise.native.handle_valid(ped) then return end
    local x = try("ENTITY::GET_ENTITY_COORDS", "h,b->v3", ped, true)
    if not x or try("CAMERA::IS_SCREEN_FADED_OUT", "->b") ~= false then return end
    if step == "wait" then
        step, till = "soon", clock + 5.0
        arrive()
    elseif step == "soon" and clock >= till then
        vise.events.emit("atlasvi:bare", { on = true }) -- from now on none of Leonida's scenes starts any more
        nobody()
        to_start(ped)
        try("MISC::SET_WEATHER_TYPE", "u32,b,b,b,f32,b,b->", vise.joaat("HIGHPRESSURE"), true, true, true, 2.0, false, false)
        step, till = "sea", clock + 20.0
        next_look, look_till = clock + 1.5, clock + 60.0
        vise.log(string.format("empty map: at the middle of the sea, %d looks held", looks()))
    end
end)
vise.events.emit("clearair:list", {}) -- cars may be out already when this map takes the place of another one
vise.log("empty map 1.11.0 ready")
