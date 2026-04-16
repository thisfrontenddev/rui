registerForEvent("onInit", function()
    print("[NightUI] CET companion loaded")
end)

registerHotkey("nightui_test", "Open NightUI Test", function()
    print("[NightUI] Opening test popup...")
    local success, err = pcall(function()
        local inkSystem = Game.GetInkSystem()
        local layers = inkSystem:GetLayers()
        for i, layer in ipairs(layers) do
            local controllers = layer:GetGameControllers()
            for j, controller in ipairs(controllers) do
                if controller then
                    NightUITestPopup.Show(controller)
                    print("[NightUI] Popup opened!")
                    return
                end
            end
        end
        print("[NightUI] No game controller found to host popup")
    end)
    if not success then
        print("[NightUI] Error: " .. tostring(err))
    end
end)
