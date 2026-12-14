-- GTA VI MENA speed companion (VISE Luau)
-- Reads the REAL vehicle speed inside the game via natives and publishes
-- it for the GTA VI MENA launcher speedometer (F5):
--   * vise.log line:  MENA_SPEED speed=<n> mph
--   * vise.storage:   scripts/.data/mena_speed.json  {"mph": <n>}
-- On foot / no vehicle it publishes nothing, so the launcher shows --.
-- Install: copy this file into the VISE "scripts" folder beside the engine.
-- Uninstall: delete mena_speed.luau from that folder.

vise.log("MENA_SPEED companion ready")

vise.on_tick(function()
    while true do
        vise.wait(100)
        local ok = pcall(function()
            if not vise.native.available() then return end
            local okp, ped = pcall(vise.native.call, "PLAYER::PLAYER_PED_ID", "->h")
            if not okp or not vise.native.handle_valid(ped) then return end
            local okv, veh = pcall(vise.native.call, "PED::GET_VEHICLE_PED_IS_USING", "h,b->h", ped, false)
            if not okv or not vise.native.handle_valid(veh) then return end
            local oks, mps = pcall(vise.native.call, "ENTITY::GET_ENTITY_SPEED", "h->f32", veh)
            if not oks or type(mps) ~= "number" then return end
            local mph = math.max(0.0, mps) * 2.23693629
            vise.log(string.format("MENA_SPEED speed=%.1f mph", mph))
            pcall(function() vise.storage.set("mph", mph) end)
        end)
        if not ok then vise.wait(1000) end
    end
end)
