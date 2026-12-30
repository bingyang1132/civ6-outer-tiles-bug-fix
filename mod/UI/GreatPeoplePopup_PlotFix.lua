-- Base Game Bug Fixes: the game's Great People window picks this file up by its name; it replaces no file.
-- The window hides the gold and faith buttons at prices of 1,000,000 and more. They are shown again here, greyed out when
-- the game says no. Only with the fix in the DLL: without it a price above 8,388,607 is a free purchase.
local MARKER = "BASEGAMEFIX_PATRONAGE_COST";
local LIMIT, NEVER, MAX_BALANCE = 1000000, 2147483647, 8388607;	-- hidden from here on; "cannot be bought"; the most a treasury can hold

local function Show(button, cost, icon, canBuy, tooltip, person, onClick)
	button:SetText(cost .. icon);
	button:SetToolTipString(tooltip);
	button:SetVoid1(person.IndividualID);
	button:RegisterCallback(Mouse.eLClick, onClick);
	button:SetDisabled(not canBuy or cost > MAX_BALANCE or IsReadOnly());
	button:SetHide(false);
end

if tonumber(GlobalParameters[MARKER] or 0) == 1 then
	local BASE_AddRecruit = AddRecruit;
	function AddRecruit(kData, kPerson)
		-- the person's panel is the first instance the original asks for
		local panel;
		local original = InstanceManager.GetInstance;
		InstanceManager.GetInstance = function(...)
			local instance = original(...);
			panel = panel or instance;
			return instance;
		end
		local ok, err = pcall(BASE_AddRecruit, kData, kPerson);
		InstanceManager.GetInstance = original;
		if not ok then error(err, 0); end

		if panel == nil or kPerson.IndividualID == nil or kPerson.ClassID == nil or kPerson.CanRecruit or kPerson.CanReject then return; end
		local gold, faith = kPerson.PatronizeWithGoldCost, kPerson.PatronizeWithFaithCost;
		if gold ~= nil and gold >= LIMIT and gold < NEVER and panel.GoldButton and HasCapability("CAPABILITY_GREAT_PEOPLE_RECRUIT_WITH_GOLD") then
			Show(panel.GoldButton, gold, "[ICON_Gold]", kPerson.CanPatronizeWithGold, GetPatronizeWithGoldTT(kPerson), kPerson, OnGoldButtonClick);
		end
		if faith ~= nil and faith >= LIMIT and faith < NEVER and panel.FaithButton and HasCapability("CAPABILITY_GREAT_PEOPLE_RECRUIT_WITH_FAITH") then
			Show(panel.FaithButton, faith, "[ICON_Faith]", kPerson.CanPatronizeWithFaith, GetPatronizeWithFaithTT(kPerson), kPerson, OnFaithButtonClick);
		end
	end
end
