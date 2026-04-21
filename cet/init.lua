registerForEvent("onInit", function()
    print("[Rui] CET companion loaded")
end)

registerHotkey("rui_test", "Open Rui Test", function()
    print("[Rui] Opening test popup...")
    local success, err = pcall(function()
        local inkSystem = Game.GetInkSystem()
        local layers = inkSystem:GetLayers()
        for i, layer in ipairs(layers) do
            local controllers = layer:GetGameControllers()
            for j, controller in ipairs(controllers) do
                if controller then
                    RuiTestPopup.Show(controller)
                    print("[Rui] Popup opened!")
                    return
                end
            end
        end
        print("[Rui] No game controller found to host popup")
    end)
    if not success then
        print("[Rui] Error: " .. tostring(err))
    end
end)
