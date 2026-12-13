#include "SquadAutonomy.h"
#include "SquadAutonomyShopping.h"
#include "SquadAutonomyPanel.h"
#include "SquadAutonomySettings.h"
#include "SquadAutonomyModSettingsUI.h"
#include "SquadAutonomyButton.h"
#include "SquadAutonomyLocalization.h"
#include "SquadAutonomyModSettings.h"
#include "SquadAutonomyMainBarButton.h"
#include "SquadAutonomyLog.h"

#include "util/lektorExtension.h"

#include <Debug.h>

#include <ogre/OgreUTFString.h>
#include <ogre/OgreString.h>
#include <boost/scoped_ptr.hpp>
#include <ogre/OgrePrerequisites.h>
#include <kenshi/util/OgreUnordered.h>

#include <kenshi/Kenshi.h>
#include <kenshi/gui/ForgottenGUI.h>
#include <kenshi/gui/MainBarGUI.h>
#include <kenshi/gui/OptionsWindow.h>
#include <kenshi/gui/OrdersPanel.h>
#include <kenshi/gui/DatapanelGUI.h>
#include <kenshi/gui/DataPanelLine.h>
#include <kenshi/gui/ToolTip.h>
#include <kenshi/gui/SquadManagementScreen.h>
#include <kenshi/gui/DialogueWindow.h>
#include <kenshi/gui/MessageBoxManager.h>
#include <kenshi/gui/InventoryGUI.h>

#include <kenshi/util/hand.h>
#include <kenshi/util/PerfTimer.h>
#include <kenshi/util/UtilityT.h>
#include <kenshi/Globals.h>
#include <kenshi/GameWorld.h>
#include <kenshi/GameData.h>
#include <kenshi/RootObject.h>
#include <kenshi/RootObjectFactory.h>
#include <kenshi/PlayerInterface.h>
#include <kenshi/Character.h>
#include <kenshi/CharMovement.h>
#include <kenshi/CharBody.h>
#include <kenshi/CharStats.h>
#include <kenshi/RaceData.h>
#include <kenshi/AI/AI.h>
#include <kenshi/AI/AITaskSystem.h>
#include <kenshi/AI/AIPackage.h>
#include <kenshi/AI/Blackboard.h>
#include <kenshi/Tasker.h>
#include <kenshi/Faction.h>
#include <kenshi/Inventory.h>
#include <kenshi/FactionRelations.h>
#include <kenshi/Platoon.h>
#include <kenshi/StateBroadcastData.h>
#include <kenshi/SaveManager.h>
#include <kenshi/SaveFileSystem.h>
#include <kenshi/SharedKing.h>
#include <kenshi/Town.h>
#include <kenshi/Building/Building.h>
#include <kenshi/Building/UseableStuff.h>
#include <kenshi/Building/StorageBuilding.h>
#include <kenshi/Building/FarmBuilding.h>
#include <kenshi/Building/ProductionBuilding.h>
#include <kenshi/Building/GatewayBuilding.h>
#include <kenshi/Building/DoorStuff.h>
#include <kenshi/Building/ResearchBuilding.h>
#include <kenshi/Research.h>
#include <kenshi/Gear.h>
#include <kenshi/GunClass.h>
#include <kenshi/TradeCulture.h>

#include <mygui/MyGUI_Gui.h>
#include <mygui/MyGUI_Window.h>
#include <mygui/MyGUI_Button.h>
#include <mygui/MyGUI_Delegate.h>

#include <core/Functions.h>
#include <fstream>
#include <codecvt>
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

/*class TaskPathfinder 
{
public:
    class Node;
};
bool solve(std::deque<TaskPathfinder::Node*>& output, TaskType desiredTask, const hand& target, const Ogre::Vector3& loc, const hand& _debugHandle, bool playerOrder);// public RVA = 0x50F080
bool (*TaskPathfinder_Node_solve)(TaskPathfinder::Node*, std::deque<TaskPathfinder::Node*>& output, 
    TaskType desiredTask, const hand& target, const Ogre::Vector3 loc, const hand& _debugHandle, bool playerOrder) = nullptr;
TaskPathfinder::Node* createNode(TaskData* dat, const hand& subj, const Ogre::Vector3& loc, TaskPathfinder::Node* _creator);
TaskPathfinder::Node* (*TaskPathfinder_Node_createNode)(TaskPathfinder::Node* self, TaskData* dat, const hand& subj, const Ogre::Vector3& loc, TaskPathfinder::Node* _creator);
bool (*TaskRepertoire_hasTask)(TaskRepertoire* self, TaskType key) = nullptr;*/

namespace SquadAutonomy
{
    // functions/variables that aren't available in KenshiLib
    // we assign addresses for them in startPlugin
    ogre_unordered_map<TaskType, TaskData*>::type* taskTypetaskData = nullptr;
    const TaskData* (*getTaskDataConst)(TaskType key) = nullptr;
    std::map<hand, float>* rentedBeds = nullptr;
    std::string* _MainColorCode = nullptr;
    std::string* _GreyedColorCode = nullptr;
    bool (*EscMenu_openedOtherWindows)(class EscMenu*) = nullptr;
    bool (*Package_HangAroundBar_signalStart)(AIPackage*) = nullptr; //0x291eb0 GOG 0x291a40
    bool (*Package_HangAroundBar_signalEnd)(AIPackage*) = nullptr; //0x2917d0 GOG 0x291360 
    void (*Package_HangAroundBar_activateAndSetup)(AIPackage*) = nullptr; //0x293290 GOG 0x292e20
    bool (*Package_WanderingTrader_signalStart)(AIPackage*) = nullptr;
    bool (*Package_WanderingTrader_signalEnd)(AIPackage*) = nullptr; //0x286a10 GOG 0x2865a0
    void (*Package_WanderingTrader_activateAndSetup)(AIPackage*) = nullptr; //0x286700
    //void (*Package_WanderingTrader_clearMissionTown)(AIPackage*) = nullptr; //0x288b90
    bool (*CharBody_NV_setCurrentAction)(CharBody*, Tasker*) = nullptr;
    Building* (*Task_ManTheGate_FindGate)(Tasker*, Character*, hand) = nullptr;
    void (*Task_ManTheGate_Update)(Tasker*, CharBody*) = nullptr;
    void (*CharMovement_NV_setDestination)(CharBody*, Ogre::Vector3, UpdatePriority, bool) = nullptr;
    void (*Task_MoveToDoor_Gate_ChooseSide_gatePosition)(Tasker*, Ogre::Vector3&, CharBody*) = nullptr;
    void (*Task_OpenDoor_StartAction)(Tasker*, CharBody*) = nullptr;
    void (*Task_OpenDoor_Update)(Tasker*, CharBody*) = nullptr;
    void (*Task_Shopping_StartAction)(Tasker*, CharBody*) = nullptr; //0x33a480
    void (*Task_Shopping_Update)(Tasker*, CharBody*) = nullptr; //0x33a480
    void (*Task_FillMachine_putStolenItemsInStorage)(Tasker*, Inventory*, Building*) = nullptr; //0x340d40
    Building* (*BuildingFinderClass_getNearest)(BuildingFinderClass*) = nullptr;//0x9fa0b0
    std::vector<Building*>* buildingFinderBuildings = nullptr;//0x2037e58
    int* buildingFinderBuildingsCount = nullptr;//0x2037e50
    float (*SpeedSelector_getMoveSpeed)(class SpeedSelector*, Character*, MoveSpeed) = nullptr;//0x3429d0
    Tasker* (*GOAPTaskMgr_createNewTask)(TaskRepertoire*, TaskType key, const hand& subject, taskPriority priority, float weight, Ogre::Vector3 location, int startTime, int endTime) = nullptr;
    static MyGUI::Window* (*MessageBoxManager_createMessageBox)
    (
        const std::string& title,
        const std::string& message,
        const std::vector<std::pair<std::string, int>,
        Ogre::STLAllocator<std::pair<std::string, int>,
        Ogre::GeneralAllocPolicy > >& buttons, bool modal,
        MyGUI::delegates::IDelegate1<int>* callback
    ) = nullptr;

    std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>> converter;

    //std::wstring saveName = L"SquadAutonomySave";
    std::wstring modPath = L"";
    std::wstring settingsSavePath = L"";

    bool shouldSave = false;
    bool shouldLoad = false;
    bool loadNextCall = false;

    // for use in closeGate and stayInsideGate logic
    Building* destGate = nullptr;
    float closeGateCD = 1.0;
    float closeGateCDTimer = 0;
    bool closeGateTimerOn = false;

    // bool for keeping equipped items from getting ditched in auto storage action (OPERATE_STORAGE, DITCH_ALL_RESOURCES, PUT_LOOT_IN_STORAGE)
    bool lockedEquippedItems = false;

    // for changing a TaskDatas durations
    // TaskDatas are initialised in GOAPTaskMgr::setupGOAP() iirc
    // usually when the game create a new Tasker, it'll use TaskData from a static ogre_unordered_map<TaskType, TaskData*>::type taskData
    // which means that changing the duration of a taskData = changing it for whatever uses the same taskData in the future
    // so we have to revert it back once the game is done setting up the tasker with our custom duration data
    class OriginalTaskDataDuration
    {
    public:
        float durationMin;
        float durationFuzz;
        bool isDurationBased;
        bool endsAfterTime;
        OriginalTaskDataDuration(float min, float fuzz, bool based, bool ends)
        {
            durationMin = min;
            durationFuzz = fuzz;
            isDurationBased = based;
            endsAfterTime = ends;
        }
    };
    std::unordered_map<TaskType, OriginalTaskDataDuration*> taskTypeOrigDataDuration;

    std::wstring GetCurrentDLLDirectory() {
        wchar_t path[MAX_PATH];
        HMODULE hModule = NULL;

        if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            (LPCWSTR)&GetCurrentDLLDirectory, &hModule)) {

            GetModuleFileNameW(hModule, path, MAX_PATH);
            std::wstring fullPath(path);

            size_t lastSlash = fullPath.find_last_of(L"\\/");
            if (std::wstring::npos != lastSlash) {
                return fullPath.substr(0, lastSlash + 1);
            }
            return fullPath;
        }
        return L"";
    }
    
    bool SetAI(Platoon* platoon, const std::map<int, std::vector<GameData*>>& aiPackages, bool endAction)
    {
        if (!platoon || !platoon->activePlatoon)
        {
            ou->showPlayerAMessage(Localization::lineInvalidSquad, true);
            return false;
        }
        Logger::log("Set AI for " + platoon->activePlatoon->getName(), Logger::Info, false);
        for (auto iter = platoon->activePlatoon->things.begin(); iter != platoon->activePlatoon->things.end(); ++iter)
        {
            auto obj = reinterpret_cast<Character*>(*iter);

            obj->clearAllAIGoals();

            if (endAction && obj->getBody())
            {
                CharBody* body = obj->getBody();
                StateBroadcastData* stateBroadcast = obj->getStateBroadcast();
                //ignore sleeping/sitting characters
                if (stateBroadcast && (stateBroadcast->isSleeping || stateBroadcast->isSitting))
                { }
                else body->endAction();
            }
        }

        Blackboard* bb = platoon->getBlackboard();
        bb->clearAllPackages();

        for (auto pack = aiPackages.begin(); pack != aiPackages.end(); ++pack)
        {
            auto data = pack->second;
            for (int i = 0; i < data.size(); ++i)
            {
                bb->_addPackage(data[i], pack->first);
                Logger::log("Adding " + data[i]->name + " to " + platoon->activePlatoon->getName(), Logger::Info, false);
            }
        }
        return true;
    }
    bool ResetAI(Platoon* platoon, bool endAction)
    {
        Logger::log("Reset AI for " + platoon->activePlatoon->getName(), Logger::Info, false);
        if (!platoon || !platoon->activePlatoon)
        {
            ou->showPlayerAMessage(Localization::lineInvalidSquad, true);
            return false;
        }

        Blackboard* bb = platoon->getBlackboard();
        bb->clearAllPackages();
        bb->addFallbackPackages(platoon->squadTemplate);
        bb->replaceAIPackage(platoon->squadTemplate);
        for (auto iter = platoon->activePlatoon->things.begin(); iter != platoon->activePlatoon->things.end(); ++iter)
        {
            auto obj = reinterpret_cast<Character*>(*iter);
            //obj->getMovement()->halt();
            obj->clearAllAIGoals();
            //obj->ai->resultsCache.resetAllCaches();
            if (endAction && obj->getBody())
            {
                CharBody* body = obj->getBody();
                StateBroadcastData* stateBroadcast = obj->getStateBroadcast();
                if (stateBroadcast && (stateBroadcast->isSleeping || stateBroadcast->isSitting))
                {}
                else body->endAction();
            }
        }
        return true;
    }

    // hacky function for resetting static guard when toggle stayingate on/off
    // TODO: find a better way to "refresh" the AI
    void ClearTask(Platoon* platoon, TaskType key)
    {
        if (!platoon || !platoon->activePlatoon)
        {
            return;
        }
        for (auto iter = platoon->activePlatoon->things.begin(); iter != platoon->activePlatoon->things.end(); ++iter)
        {
            auto obj = reinterpret_cast<Character*>(*iter);
            AI* ai = obj->ai;
            AITaskSytem* taskSystem = nullptr;
            if(ai) taskSystem = ai->getTaskSystem();
            Tasker* currentGoal = nullptr;
            if (taskSystem)
            {
                currentGoal = taskSystem->tryToGetCurrentGoal();
                if (currentGoal && currentGoal->key() == key)
                {
                    CharMovement* movement = obj->getMovement();
                    if (movement)
                    {
                        movement->setDestination(currentGoal->getLocation(), HIGH_PRIORITY, true);
                    }
                }
            }
        }
    }

    void OpenSquadAutonomyPanel(Platoon* platoon)
    {
        if (platoon)
        {
            SquadAutonomyPanel::getSingleton().selectSquad(*platoon);
            if (SquadAutonomyPanel::getSingleton().isVisible())
            {
                SquadAutonomyPanel::getSingleton().hide();
            }
            else
            {
                SquadAutonomyPanel::getSingleton().show();
            }
        }
    }
    void OpenSquadAutonomyPanelMainBar()
    {
        Platoon* platoon = ou->player->getCurrentPlatoon();
        OpenSquadAutonomyPanel(platoon);
    }

    void toggleCurrentSquadAutonomy()
    {
        Platoon* platoon = ou->player->getCurrentPlatoon();
        if (!platoon) return;
        auto squadSettings = SquadAutonomySettings::getSingleton().getSquadSettings(platoon);
        if (squadSettings)
        {
            squadSettings->enableAutonomy(!squadSettings->isEnabled());
            auto& squadAutonomyPanel = SquadAutonomyPanel::getSingleton();
            if (squadAutonomyPanel.isVisible())
            {
                squadAutonomyPanel.refresh();
            }
        }
    }

    // copied from KEP, I think it's for updating the UI font size when we change the font size in the settings. Not sure if needed.
    void (*ForgottenGUI_changeFontSize_orig)();
    void ForgottenGUI_changeFontSize_hook()
    {
        ForgottenGUI_changeFontSize_orig();

        SquadAutonomyPanel::getSingleton().create();
        ModSettingsUI::getSingleton().create();
    }

    void ShowModSettings(MyGUI::Widget* sender)
    {
        auto& modSettingsUI = ModSettingsUI::getSingleton();
        if (modSettingsUI.isVisible())
        {
            modSettingsUI.saveSettings();
            modSettingsUI.hide();
        }
        else
        {
            modSettingsUI.show();
        }
    }

    // TODO: there's a Mod Config Menu that was released, should look into using that instead and leave this as a fallback
    void (*OptionsWindow_create_orig)(OptionsWindow* thisptr);
    void OptionsWindow_create_hook(OptionsWindow* thisptr)
    {
        OptionsWindow_create_orig(thisptr);
        if (!thisptr) return;
        ModSettingsUI::getSingleton().setOptionsWindow(thisptr);

        Logger::log("Create settings Button in Options", Logger::Info, false);
        auto tabCount = thisptr->tabs->getItemCount();
        std::vector<int> catList(tabCount);
        int maxCat = 0;
        int cat = 0x0;
        DataPanelLine* modLine = nullptr;
        DatapanelGUI* settingsPanel = nullptr;
        for (size_t i = 0; i < tabCount; i++)
        {
            auto panel = *(thisptr->tabs->getItemDataAt<DatapanelGUI*>(i, false));
            //auto itemName = thisptr->tabs->getItemNameAt(i);
            // From KEP: mod category = 0x0
            // broke when mod like Return Of Life add new tab and pushed this one away
            // itemName = MODS *differ per language so not useful
            // panel name = Active_Mods
            if (panel && panel->panelName == "Active_Mods")
            {
                settingsPanel = panel;
                break;
            }
        }
        if (!settingsPanel) Logger::log("Can't find MODS category in the Options Menu", Logger::Warning);
        else
        {
            std::string identifier = "SquadAutonomy";
            for (int i = 0; i < settingsPanel->getNumLines(cat); ++i)
            {
                //Logger::log("ModLine: " + settingsPanel->getLineByNum(cat, i)->keyValue);
                auto line = settingsPanel->getLineByNum(cat, i);
                if (line)
                {
                    std::string key = line->keyValue;
                    int slash = -1;
                    std::string modName = "";
                    key.erase(0, key.find_first_not_of(" \t"));
                    slash = key.find('-');
                    if (slash == std::string::npos)
                    {
                        continue;
                    }

                    modName = key.substr(slash + 1);
                    modName.erase(0, modName.find_first_not_of(" \t"));
                    //DebugLog(modName);
                    if (modName == identifier)
                    {
                        modLine = line;
                        break;
                    }
                }
            }
            if (modLine && modLine->w2)
            {
                //w2 = right side text (in this case it's "version x")

                int right = modLine->w2->getRight() - modLine->w2->getTextSize().width;// / settingsPanel->getWidget()->getSize().width;
                int width = modLine->w2->getTextSize().width;
                int top = modLine->w2->getTop();// / settingsPanel->getWidget()->getSize().height;
                int height = modLine->w2->getHeight();// / settingsPanel->getWidget()->getSize().height;
                auto btn = modLine->w2->getParent()->createWidget<MyGUI::Button>("Kenshi_Button1", right - width, top, width, height, MyGUI::Align::Left | MyGUI::Align::Top, "SquadAutonomySettingsBtn");
                btn->setCaption(Localization::gettext("Settings"));
                int marginWidth = width - btn->getTextRegion().width;
                width = btn->getTextSize().width + marginWidth;
                int marginHeight = height - btn->getTextRegion().height;
                height = btn->getTextSize().height + marginHeight;
                btn->setSize(width, height);
                btn->setPosition(right - width, top);
                btn->eventMouseButtonClick += MyGUI::newDelegate(ShowModSettings);

            }
            else Logger::log("Can't find mod line", Logger::Warning);
        }
    }

    void (*saveOptions_orig)(OptionsWindow* thisptr);
    void saveOptions_hook(OptionsWindow* thisptr)
    {
        saveOptions_orig(thisptr);
        if (!thisptr) return;
        ModSettingsUI::getSingleton().saveSettings();
    }

    /*void (*closeButton_orig)(OptionsWindow* thisptr, MyGUI::Widget* _sender);
    void closeButton_hook(OptionsWindow* thisptr, MyGUI::Widget* _sender)
    {
        auto& modSettingsUI = ModSettingsUI::getSingleton();
        const bool modSettingsVisible = modSettingsUI.isVisible();

        closeButton_orig(thisptr, _sender);
        if (!thisptr) return;
        // reopen the mod menu so you can use it outside of the options menu
        if (modSettingsVisible && !modSettingsUI.isVisible())
        {
            modSettingsUI.show();
        }
    }*/

    std::vector<std::unique_ptr<SquadAutonomyButton>> squadAutButtons;

    MainBarGUI* (*MainbarGUICONSTRUCTOR_orig)(MainBarGUI* thisptr);
    MainBarGUI* MainbarGUICONSTRUCTOR_hook(MainBarGUI* thisptr)
    {
        MainBarGUI* orig = MainbarGUICONSTRUCTOR_orig(thisptr);

        if (orig->getWidget())
        {
            MainBarButton::getSingleton().createButton(*orig->getWidget());
        }

        return orig;
    }

    void (*MainbarGUIDESTRUCTOR_orig)(MainBarGUI* thisptr);
    void MainbarGUIDESTRUCTOR_hook(MainBarGUI* thisptr)
    {
        if (thisptr->getWidget())
        {
            MainBarButton::getSingleton().destroyButton(*thisptr->getWidget());
        }

        MainbarGUIDESTRUCTOR_orig(thisptr);
    }

    void (*_NV_update_orig)(MainBarGUI* thisptr);
    void _NV_update_hook(MainBarGUI* thisptr)
    {
        _NV_update_orig(thisptr);
        Platoon* platoon = ou->player->getCurrentPlatoon();
        auto squadSettings = SquadAutonomySettings::getSingleton().getSquadSettings(platoon);
        if (squadSettings)
        {
            MainBarButton::getSingleton().updateCaption(squadSettings->isEnabled());
        }
        MainBarButton::getSingleton().updateButton();
    }

    void UpdatePanelSelectedSquad()
    {
        auto& squadAutonomyPanel = SquadAutonomyPanel::getSingleton();
        Platoon* platoon = ou->player->getCurrentPlatoon();
        if (platoon)
        {
            if (squadAutonomyPanel.isVisible())
            {
                squadAutonomyPanel.selectSquad(*platoon);
                squadAutonomyPanel.refresh();
            }
        }
    }

    
    // next 3 hooks are for updating currently selected squad
    void (*_NV_autoChangeSelectedObject_orig)(MainBarGUI* thisptr, const hand& obj);
    void _NV_autoChangeSelectedObject_hook(MainBarGUI* thisptr, const hand& obj)
    {
        _NV_autoChangeSelectedObject_orig(thisptr, obj);
        UpdatePanelSelectedSquad();
    }

    void (*tabPlatoonChange_orig)(MainBarGUI* thisptr, MyGUI::TabControl* _sender, unsigned __int64 _index);
    void tabPlatoonChange_hook(MainBarGUI* thisptr, MyGUI::TabControl* _sender, unsigned __int64 _index)
    {
        tabPlatoonChange_orig(thisptr, _sender, _index);
        auto& squadAutonomyPanel = SquadAutonomyPanel::getSingleton();
        UpdatePanelSelectedSquad();
    }

    void (*cycleSquad_orig)(PlayerInterface* thisptr);
    void cycleSquad_hook(PlayerInterface* thisptr)
    {
        // your code before/instead of the original
        cycleSquad_orig(thisptr);
        UpdatePanelSelectedSquad();
    }
    
    
    void (*SquadCellView_update_orig)(SquadManagementScreen::SquadCellView* thisptr, const MyGUI::IBDrawItemInfo& _info, SquadManagementScreen::SquadData* _data);
    void SquadCellView_update_hook(SquadManagementScreen::SquadCellView* thisptr, const MyGUI::IBDrawItemInfo& _info, SquadManagementScreen::SquadData* _data)
    {
        SquadCellView_update_orig(thisptr, _info, _data);

        const auto& settingsValues = ModSettings::getSingleton().getValues();

        bool createNew = true;
        for (int i = 0; i < squadAutButtons.size(); ++i)
        {
            if (squadAutButtons[i]->getSquadCellView() == thisptr)
            {
                createNew = false;
            }

            squadAutButtons[i]->setVisible(settingsValues.showInSquad);
        }

        if(createNew)
        {
            squadAutButtons.emplace_back(new SquadAutonomyButton(*thisptr));
            squadAutButtons.back()->setVisible(settingsValues.showInSquad);
        }
    }


    void (*removeSquad_orig)(SquadManagementScreen* thisptr, SquadManagementScreen::SquadData* squad);
    void removeSquad_hook(SquadManagementScreen* thisptr, SquadManagementScreen::SquadData* squad)
    {
        auto& settings = SquadAutonomySettings::getSingleton();
        Platoon* platoon = nullptr;
        if (squad->platoon) platoon = squad->platoon->me;
        if (platoon)
        {
            settings.removeSquadSettings(platoon);
        }
        removeSquad_orig(thisptr, squad);
    }

    // for closing panels when pressing ESC
    bool (*EscMenu_openedOtherWindows_orig)(void*);
    bool EscMenu_openedOtherWindows_hook(void* self)
    {
        auto out = EscMenu_openedOtherWindows_orig(self);
        if (out)
        {
            SquadAutonomyPanel::getSingleton().hide();
            ModSettingsUI::getSingleton().hide();
        }
        else
        {
            auto& settingsPanel = SquadAutonomyPanel::getSingleton();
            if (settingsPanel.isVisible())
            {
                settingsPanel.hide();
                out = true;
            }
            auto& modSettingsPanel = ModSettingsUI::getSingleton();
            if (modSettingsPanel.isVisible())
            {
                modSettingsPanel.saveSettings();
                modSettingsPanel.hide();
                out = true;
            }
        }
        return out;
    }

    // saving the squad settings
    // we don't save our settings right away because the folder will be unaccessible during this process
    // instead set shouldSave to true and do the saving after SaveManager::Execute
    int (*saveGame_orig)(SaveManager* thisptr, const std::string& location, const std::string& name);
    int saveGame_hook(SaveManager* thisptr, const std::string& location, const std::string& name)
    {
        auto& settings = SquadAutonomySettings::getSingleton();
        for (int i = 0; i < settings.squadSettings.size(); ++i)
        {
            SquadSettingsInfo* squadSettings = settings.squadSettings[i].get();
            if (!squadSettings->isEnabled()) continue;
            ResetAI(squadSettings->getSquad());
            squadSettings->unassignSquadHome();
        }
        shouldSave = true;
        settingsSavePath = converter.from_bytes(location) + converter.from_bytes(name) + L'/';
        
        int result = saveGame_orig(thisptr, location, name);

        return result;
    }
    // loading the squad settings
    // same as saving
    int (*loadGame_orig)(SaveManager* thisptr, const std::string& location, const std::string& name);
    int loadGame_hook(SaveManager* thisptr, const std::string& location, const std::string& name)
    {
        int result = loadGame_orig(thisptr, location, name);
        if (result != 0) return result;
        shouldLoad = true;
        SquadAutonomySettings::getSingleton().initialized = false;
        settingsSavePath = converter.from_bytes(location) + converter.from_bytes(name) + L'/';
        return result;
    }

    void (*execute_orig)(SaveManager* thisptr);
    void execute_hook(SaveManager* thisptr)
    {
        execute_orig(thisptr);
        if (shouldSave)
        {
            auto& settings = SquadAutonomySettings::getSingleton();
            // check if can open save file (it always fails the first time when auto-save for some reason)
            if (settings.saveSettings(settingsSavePath))
            {
                SquadAutonomySettings::getSingleton().loadSettings(settingsSavePath);
                shouldSave = false;
            }
        }
        else if (shouldLoad)
        {
            // convenient function, wonder if there's one for saving
            if (ou && !ou->isLoadingFromASaveGame())
            {
                SquadAutonomySettings::getSingleton().loadSettings(settingsSavePath);
                SquadAutonomySettings::getSingleton().initialized = true;
                shouldLoad = false;
            }
        }
    }

    // for assigning home to homeless squad (mostly the wandering squad)
    // used to do this by getting everything towns and compare the distance to each
    // changed to using currentTownLocation from blackboard
    void SetNearestFriendlyTownAsHome(Platoon* squad)
    {
        if (!squad) return;
        /*float score = std::numeric_limits<float>::max();
        auto factions = *ou->factionMgr->getAllFactions();*/
        Character* leader = squad->getSquadLeader();
        if (!leader) return;
        TownBase* currentTown = nullptr;
        //Blackboard* bb = squad->getBlackboard();
        ActivePlatoon* activeSquad = squad->activePlatoon;
        /*
        TownType tts[] = { TOWN_TOWN, TOWN_VILLAGE, TOWN_MILITARY, TOWN_OUTPOST, TOWN_SLAVE_CAMP};
        size_t length = sizeof(tts) / sizeof(tts[0]);
        for (int i = 0; i < length; ++i)
        {
            Town* town = shou->townList->getNearestTown(leader->pos, nullptr, nullptr, squad->getFaction(), tts[i]);
            if (town)
            {
                Faction* faction = town->getFaction();
                if (faction && faction->relations && faction->relations->isEnemy(squad->getFaction())) continue;
                float distance = town->squaredDistanceTo(leader->pos);
                if (minDistance > distance)
                {
                    currentTown = town;
                    minDistance = distance;
                }
            }
        }
        */
        float minDistance = std::numeric_limits<float>::max();
        lektor<RootObject*> towns = shou->townList->getAllTowns();
        //DebugLog("set nearest towns list size: " + sc::toString(towns.size()));
        for (int i = 0; i < towns.size(); ++i)
        {
            hand hand = towns[i]->getHandle();
            if (!hand) continue;
            TownBase* town = hand.getTown();
            if (town)
            {
                switch (town->townType)
                {
                case TownType::TOWN_NULL:
                case TownType::TOWN_POI:
                case TownType::TOWN_RUINS:
                case TownType::TOWN_PRISON:
                case TownType::TOWN_NEST:
                case TownType::TOWN_NEST_MARKER:
                    continue;
                default:
                    break;
                }
            }
            float distance = town->squaredDistanceTo(leader->pos);
            if (minDistance < distance) continue;
            Faction* faction = town->getFaction();
            if (faction && faction->relations && faction->relations->isEnemy(squad->getFaction())) continue;
            currentTown = town;
            minDistance = distance;

        }
        Building* home = nullptr;
        if (currentTown)
        {
            if (leader && leader->isInsideBuilding)
            {
                Building* building = leader->isInsideBuilding.getBuilding();
                /*
                if (!building)
                {
                    auto bars = currentTown->findAllBuildingsOfType(BD_BAR, leader);
                    if (bars->size() > 0)
                    {
                        building = bars->at(UtilityT::randomInt(0, bars->size() - 1));
                    }
                }
                */
                Faction* buildingFaction = nullptr;
                Faction* myFaction = leader->getFaction();
                if (building)
                {
                    buildingFaction = building->getFaction();
                    if (buildingFaction && myFaction)
                    {
                        if (myFaction == buildingFaction || (buildingFaction->relations && buildingFaction->relations->isAlly(myFaction)))
                        {
                            home = building;
                        }
                    }
                }
            }
        }
        if (activeSquad)
        {
            for (auto it = activeSquad->things.begin(); it != activeSquad->things.end(); ++it)
            {
                Character* obj = reinterpret_cast<Character*>(*it);
                StateBroadcastData* state = obj->getStateBroadcast();
                if (state) state->homeBuilding = home;
                Ownerships* own = obj->getOwnerships();
                if (own)
                {
                    own->_homeBuilding = home;
                    own->_homeTown = currentTown;
                }
            }
        }
        squad->getOwnerships()->_homeBuilding = home;
        squad->getOwnerships()->_homeTown = currentTown;
    }

    // finding "optimal" bed
    // criteria is efficiency > cost > distance
    UseableStuff* FindOptimalBed(Character* character, AI* ai, bool usePaidBeds, const std::vector<UseableStuff*> beds, bool ownFactionOnly = false)
    {
        float minDist = std::numeric_limits<float>::max();
        float maxEfficiency = std::numeric_limits<float>::lowest();
        float minCost = std::numeric_limits<float>::max();
        UseableStuff* optimalBed = nullptr;
        Faction* ownFaction = character->getFaction();
        AITaskSytem* taskSystem = ai->getTaskSystem();
        if (!taskSystem) return nullptr;
        for (uint32_t i = 0; i < beds.size(); ++i)
        {
            UseableStuff* b = beds[i];
            if (taskSystem->isPathImpossible(b)) continue;
            if (b->getBuildState() == 0) continue;

            if (b->getOccupant())
            {
                if (b->getOccupant() == character->getHandle())
                {
                    return b;
                }
                continue;
            }
            if (ownFactionOnly)
            {
                Faction* faction = b->getFaction();
                if (ownFaction && faction)
                {
                    if (faction != ownFaction)
                    {
                        continue;
                    }
                }
            }
            if (!b->data) continue;

            float efficiency = b->getProductionMult();
            auto it = b->getProductionMult();
            //b->data->fdata.find("output rate");
            //if (b->data->fdata.size() > 0 && it != b->data->fdata.end())
            //    efficiency = it->second;

            int cost = 0;
            cost = b->getCostToUse(character);

            //DebugLog("rentedBeds : " + sc::toString((*rentedBeds).size()));
            if (rentedBeds)
            {
                for (auto it = (*rentedBeds).begin(); it != (*rentedBeds).end(); ++it)
                {
                    UseableStuff* rentedBed = nullptr;
                    Building* building = nullptr;
                    if (it->first) building = it->first.getBuilding();
                    if (building) rentedBed = building->getUseableStuff();
                    if (rentedBed)
                    {
                        if (rentedBed == b)
                        {
                            //TODO: check time as well
                            //DebugLog("Bed already rented!");
                            float currentTime = ou->getTimeStamp_inGameHours().getTotalHours();
                            //DebugLog("Time now: " + sc::toString(currentTime) + " rented time: " + sc::toString(it->second));
                            if (currentTime - it->second < 24.0)
                            {
                                //DebugLog("Bed was rented!");
                                cost = 0;
                                break;
                            }
                        }
                    }
                }
            }

            if (cost == -1 || (!usePaidBeds && cost > 0)) continue;

            float distanceScore = b->getPosition().squaredDistance(character->getPosition());

            bool better = false;
            if (efficiency > maxEfficiency) {
                better = true;
            }
            else if (efficiency == maxEfficiency) {
                if (cost < minCost) {
                    better = true;
                }
                else if (cost == minCost && distanceScore < minDist) {
                    better = true;
                }
            }

            if (better) {
                optimalBed = b;
                maxEfficiency = efficiency;
                minCost = cost;
                minDist = distanceScore;
            }
        }
        if (optimalBed)
        {
            if (optimalBed->getOccupant()) return nullptr;
            else return optimalBed;
        }
        return nullptr;
    }

    hand FindOptimalBed(Character* character, bool usePaidBeds)
    {
        if (!character) return nullptr;
        AI* ai = character->ai;
        if (!ai) return nullptr;
        UseableStuff* optimalBed = nullptr;

        RaceData* race = character->getRace();
        std::vector<UseableStuff*> beds;

        TownBase* currentTown = character->getCurrentTownLocation();
        if (currentTown)
        {
            // TODO: Prioritize homebuilding
            BuildingFunction bf = BF_BED;
            if (race && race->robot)
            {
                bf = BF_SKELETON_BED;
            }
            lektor<Building*>* bedBuildings = currentTown->findAllBuildingsWithFunction(bf, character);
            if (!bedBuildings) return nullptr;
            for (int i = 0; i < bedBuildings->size(); ++i)
            {
                if (!bedBuildings->at(i)) continue;
                UseableStuff* bed = bedBuildings->at(i)->getUseableStuff();
                if (bed) beds.push_back(bed);
            }
            // prioritize beds from own faction
            optimalBed = FindOptimalBed(character, ai, false, beds, true);
            if (optimalBed) return optimalBed->getHandle();
            // if there's none then find again without limiting to just own faction
            optimalBed = FindOptimalBed(character, ai, usePaidBeds, beds);
        }
        if (optimalBed) return optimalBed->getHandle();
        else return nullptr;

    }

    bool ImNearestFree(Character* character, UseableStuff* useable)
    {
        if (!character || !useable) return false;
        ActivePlatoon* squad = character->getPlatoon();
        float minDist = character->getPosition().squaredDistance(useable->getPosition());
        for (auto it = squad->things.begin(); it != squad->things.end(); ++it)
        {
            Character* obj = reinterpret_cast<Character*>(*it);
            if (character == obj) continue;
            CharBody* body = obj->getBody();
            AI* ai = obj->getAI();
            AITaskSytem* taskSystem = nullptr;
            if (ai) taskSystem = ai->getTaskSystem();
            Tasker* currentGoal = taskSystem->tryToGetCurrentGoal();
            if (currentGoal) continue;
            Tasker* currentOrder = taskSystem->getFirstOrder();
            if (currentOrder) continue;
            if (!body->isIdle()) continue;
            float dist = obj->pos.squaredDistance(useable->pos);
            if (dist >= minDist) continue;
            if (taskSystem && taskSystem->isPathImpossible(useable)) continue;
            
            (obj->displayName + " is closer to " + useable->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING, false);
            return false;
        }
        return true;
    }

    bool IShouldHaul(Character* character, Building* useable, Building* storage, bool takeFrom = false)
    {
        if (!character || !useable) return false;
        ActivePlatoon* squad = character->getPlatoon();
        if (!squad) return false;
        Ogre::Vector3 useablePos = useable->getPosition();
        float minDist = character->getPosition().squaredDistance(useablePos);
        Building* to = takeFrom ? useable : storage;
        Building* from = takeFrom ? storage : useable;
        for (auto it = squad->things.begin(); it != squad->things.end(); ++it)
        {
            Character* obj = reinterpret_cast<Character*>(*it);
            if (!obj) continue;
            if (character == obj) continue;
            CharBody* body = obj->getBody();
            AI* ai = obj->getAI();
            AITaskSytem* taskSystem = nullptr;
            if (ai) taskSystem = ai->getTaskSystem();
            if (!taskSystem) continue;

            Tasker* currentOrder = taskSystem->getFirstOrder();
            if (currentOrder)
            {
                if (from && currentOrder->key() == COLLECT_OUTPUT_RESOURCE && currentOrder->subject == from)
                {
                    Logger::logDebug(obj->displayName + " already has a hauling order from " + from->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING, false);
                    return false;
                }
                if (to && currentOrder->key() == OPERATE_STORAGE && currentOrder->subject == to)
                {
                    Logger::logDebug(obj->displayName + " already has a hauling order to " + to->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING, false);
                    return false;
                }
                continue;
            }

            if (!body) continue;
            
            Tasker* currentAction = body->getCurrentAction();
            if (currentAction)
            {
                if (from && currentAction->key() == COLLECT_OUTPUT_RESOURCE && currentAction->subject == from)
                {
                    Logger::logDebug(obj->displayName + " is already hauling from " + from->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING, false);
                    return false;
                }
                if (to && currentAction->key() == OPERATE_STORAGE && currentAction->subject == to)
                {
                    Logger::logDebug(obj->displayName + " is already hauling to " + to->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING, false);
                    return false;
                }
                continue;
            }
            
            float dist = obj->getPosition().squaredDistance(useablePos);
            if (dist >= minDist) continue;
            if (taskSystem->isPathImpossible(useable)) continue;
            Logger::logDebug(obj->displayName + " is closer to " + useable->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING, false);
            return false;
        }
        return true;
    }

    // the base game AI::findResourceStorageBulidingFor has a flaw where it counts inputs for having the resource needed
    // which led to problems like Plate Beating Station telling us it has iron resources we can use for Iron Refinery
    StorageBuilding* FindResourceStorageBuildingFor(AI* ai, GameData* needed, StorageBuilding* skip, std::vector<UseableStuff*>& toCheck, bool takeFrom = false)
    {
        //lektor<Building*> buildings;
        //ai->getAllLocalMachines(buildings, 67118134); //buildingfunction bitmask (I think?) copied from AI::findResourceStorageBulidingFor
        if (!ai || !needed) return nullptr;
        Character* character = ai->getCharacter();
        if (!character) return nullptr;
        Ogre::Vector3 myPos = character->getPosition();

        AITaskSytem* taskSystem = ai->getTaskSystem();
        float minDist = std::numeric_limits<float>::max();
        StorageBuilding* best = nullptr;
        for (int i = 0; i < toCheck.size(); ++i)
        {
            StorageBuilding* storage = toCheck[i]->getFunctionStuff();
            if (!storage) continue;
            if (skip && storage->getGameData() == skip->getGameData()) continue;
            if (!storage->getInventory()) continue;

            if (takeFrom)
            {
                if (!storage->getInventory()->countItems(needed)) continue;
                
                ProductionBuilding* production = storage->getProductionBuilding();
                if (production)
                {
                    // check if the resource is an output
                    // TODO: handle modded building with multiple outputs?
                    if (production->getProductionItemData() != needed) continue;
                }
            }
            else
            {
                //TODO: check if this check for full storage
                if (!storage->canHaveSomeOfThese(needed)) continue;
                if (!storage->hasRoomForItem(needed)) continue;
                ProductionBuilding* production = storage->getProductionBuilding();
                if (production)
                {
                    lektor<GameData*> out;
                    production->getResourcesNeededBecauseNotFull(out);
                    bool needThis = false;
                    for (int j = 0; j < out.size(); ++j)
                    {
                        if (out[j] == needed)
                        {
                            needThis = true;
                            break;
                        }
                    }
                    if (!needThis) continue;
                }
            }
            float dist = myPos.squaredDistance(storage->getPosition());
            if (dist >= minDist) continue;
            if (taskSystem && taskSystem->isPathImpossible(storage)) continue;
            minDist = dist;
            best = storage;
        }
        return best;
    }

    bool HasRoomFor(Character* character, GameData* item)
    {
        if (!character || !item || !character->getInventory()) return false;
        return character->getInventory()->hasRoomForItem(item);
    }

    // criteria is labourPriority > operators count > distance
    UseableStuff* FindOptimalLabourFromList(Character* character, AI* ai, Ownerships* own, const std::vector<std::pair<int,UseableStuff*>>& useables, UseableStuff* current, SquadSettingsInfo* settings, 
        StorageBuilding* &labourStorage, bool& takeFromStorage, bool& operateStorage)
    {
        if (!character || !ai || !own || !settings) return nullptr;
        AITaskSytem* taskSystem = ai->getTaskSystem();
        if (!taskSystem) return nullptr;

        UseableStuff* optimalLabour = nullptr;
        labourStorage = nullptr;
        takeFromStorage = false;
        float minDist = std::numeric_limits<float>::max();
        int minOperators = std::numeric_limits<int>::max();
        int maxPriority = 0;
        bool urgentOnly = false;
        const float homeDistWeight = 2.0;
        Ogre::Vector3 characterPos = character->getPosition();
        Ogre::Vector3 homePos = Ogre::Vector3::ZERO;
        Building* homeBuilding = nullptr;
        if (!own->_homeBuilding.isNull() && own->_homeBuilding.getBuilding()) homeBuilding = own->_homeBuilding.getBuilding();
        if (homeBuilding) homePos = homeBuilding->getPosition();
        TownBase* town = own->_homeTown;
        if (!town && shou && shou->townList) town = shou->townList->getNearestTown(ai->getPosition(), ai->getFaction(), nullptr, nullptr, TOWN_NULL);
        if (!town) return nullptr;

        Logger::logDebug("Find optimal Labour from list", Logger::LABOUR | Logger::AI_TARGETFINDING, true);
        for (int i = 0; i < useables.size(); ++i)
        {
            auto useable = useables[i].second;
            if (!useable) continue;
            Logger::logDebug("Check labour: " + useable->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING, true);
            int operators = useable->numOperatorsMax > 0? useable->currentOperators.size() : 1;
            bool useableIsCurrent = (current && useable == current);
            if (useableIsCurrent && operators > 0) operators -= 1;

            bool inHome = (homeBuilding && useable->isFurniture() && useable->furnitureParentBuilding() == homeBuilding);
            int priority = useables[i].first;
            if (priority < maxPriority) continue;
            Ogre::Vector3 useablePos = useable->getPosition();
            float characterDist = useablePos.squaredDistance(characterPos);
            float homeDist = 0.0;
            if (!inHome && homeBuilding)
            {
                homeDist = useablePos.squaredDistance(homePos) * homeDistWeight;
            }
            
            float dist = characterDist + homeDist;
            bool takeFrom = false;
            bool doOperateStorage = false;
            bool urgent = false;
            StorageBuilding* storage = nullptr;

            if (useable->getBuildState() == 0) continue;

            if (!ImNearestFree(character,useable)) continue;

            ProductionBuilding* production = useable->getProductionBuilding();
            if (production)
            {
                bool canHaulTo = false;
                std::vector<UseableStuff*> toCheck;
                BuildingFunction bfs[] = { BF_MINE, BF_RESOURCE_STORAGE, BF_REFINERY, BF_CRAFTING,
                                     BF_GENERATOR, BF_GENERAL_STORAGE, BF_RAIN_COLLECTOR, BF_LIQUID_TANK };
                size_t length = sizeof(bfs) / sizeof(bfs[0]);
                for (int i = 0; i < length; ++i)
                {
                    auto list = town->findAllBuildingsWithFunction(bfs[i], character);
                    if (!list) continue;
                    for (int j = 0; j < list->size(); ++j)
                    {
                        auto useable = list->at(j) ? list->at(j)->getUseableStuff() : nullptr;
                        if (useable) toCheck.push_back(useable);
                    }
                }
                StorageBuilding* target = nullptr;

                // if production is full then order someone to put it in storage
                // if there's no compatible storage then ignore the building
                if (production->productionState == ProductionBuilding::PRODUCTION_FULL)
                {
                    Logger::logDebug("Production full", Logger::LABOUR | Logger::AI_TARGETFINDING);
                    target = FindResourceStorageBuildingFor(ai, production->getProductionItemData(), production, toCheck, false);
                    canHaulTo = HasRoomFor(character, production->getProductionItemData()) && IShouldHaul(character, production, target);
                    if (target)
                    {
                        Logger::logDebug(character->displayName + " -> " + production->displayName + " production full. Can haul " + production->getProductionItemData()->name + " to : " + target->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING, false);
                        if (canHaulTo)
                        {
                            storage = target;
                            doOperateStorage = true;
                            urgent = true;
                            takeFrom = false;
                        }
                        else continue;
                    }
                    else continue;
                }

                
                if (!doOperateStorage)
                {
                    FarmBuilding* farmBuilding = dynamic_cast<FarmBuilding*>(production);
                    if (farmBuilding && (farmBuilding->grown >= 1.0 || farmBuilding->deathThreshold <= farmBuilding->died))
                    {
                        Logger::logDebug(farmBuilding->displayName + " is operable", Logger::LABOUR | Logger::AI_TARGETFINDING);
                    }
                    else
                    {
                        
                        // if one of the input is empty then find resources from other storages
                        // if none found then ignore
                        for (int j = 0; j < production->getNumConsumtionItems(); ++j)
                        {
                            auto cItem = production->getConsumtionItems(j);
                            if (!cItem || !cItem->item) continue;
                            if (cItem->isFull()) continue;
                            bool inputEmpty = cItem->isEmpty();
                            bool characterHasItem = false;
                            if (character->getInventory()) characterHasItem = character->getInventory()->hasItem(cItem->item, 1);
                            if (characterHasItem && IShouldHaul(character, production, nullptr, true))
                            {
                                Logger::logDebug("Has input resource in backpack: " + cItem->item->name + " for " + production->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING, false);
                                doOperateStorage = true;
                                takeFrom = true;
                                if (inputEmpty)
                                {
                                    urgent = true;
                                    break;
                                }
                                continue;
                            }

                            StorageBuilding* source = FindResourceStorageBuildingFor(ai, cItem->item, production, toCheck, true);
                            if (source)
                            {
                                if (HasRoomFor(character, cItem->item) && IShouldHaul(character, production, source, true))
                                {
                                    Logger::logDebug(source->displayName + " has input resource: " + cItem->item->name + " for " + production->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING);

                                    storage = source;
                                    doOperateStorage = true;
                                    takeFrom = true;
                                    if (inputEmpty)
                                    {
                                        urgent = true;
                                        break;
                                    }
                                }
                            }
                        }
                        if (production->isAnyInputsEmpty() && !doOperateStorage)
                        {
                            if (production->isProductionEmpty())
                            {
                                continue;
                            }

                            if (target)
                            {
                                if (canHaulTo)
                                {
                                    storage = target;
                                    doOperateStorage = true;
                                    takeFrom = false;
                                }
                                else continue;
                            }
                            else continue;
                        }

                        if (farmBuilding)
                        {
                            if (!doOperateStorage) continue;
                            if (takeFrom && !urgent) continue;
                        }
                        if (production->numOperatorsMax <= 0)
                        {
                            if (!doOperateStorage) continue;
                        }
                    }
                }
            }
            
            Logger::logDebug(useable->displayName + ", " + sc::toString(operators) + ", " + sc::toString(dist), Logger::LABOUR | Logger::AI_TARGETFINDING);

            // if currently working on something
            if (current)
            {
                // don't refill input unless urgent while current
                if (useableIsCurrent)
                {
                    Logger::logDebug(useable->displayName + " is current", Logger::LABOUR | Logger::AI_TARGETFINDING);
                    if (!urgent)
                    {
                        doOperateStorage = false;
                    }
                    urgent = true;
                }
                else urgent = false;
            }

            if (taskSystem->isPathImpossible(useable)) continue;


            if (priority > maxPriority)
            {
                optimalLabour = useable;
                minOperators = operators;
                minDist = dist;
                maxPriority = priority;
                urgentOnly = urgent;
                labourStorage = storage;
                takeFromStorage = takeFrom;
                operateStorage = doOperateStorage;
                continue;
            }

            if (urgentOnly && !urgent)
            {
                continue;
            }
            else if (!urgentOnly && urgent)
            {
                optimalLabour = useable;
                minOperators = operators;
                minDist = dist;
                urgentOnly = urgent;
                labourStorage = storage;
                takeFromStorage = takeFrom;
                operateStorage = doOperateStorage;
                continue;
            }

            else if (operators < minOperators)
            {
                optimalLabour = useable;
                minOperators = operators;
                minDist = dist;
                labourStorage = storage;
                takeFromStorage = takeFrom;
                operateStorage = doOperateStorage;
                continue;
            }
            else if (operators > minOperators) continue;

            if (dist < minDist)
            {
                optimalLabour = useable;
                minDist = dist;
                labourStorage = storage;
                takeFromStorage = takeFrom;
                operateStorage = doOperateStorage;
            }
        }
        if (optimalLabour) Logger::logDebug(character->displayName + " found labour : " + optimalLabour->displayName + ", " + sc::toString(minOperators) + ", " + sc::toString(minDist), Logger::LABOUR | Logger::AI_TARGETFINDING, false);
        return optimalLabour;
    }

    hand FindLabourToDo(Character* character, SquadSettingsInfo* settings)
    {
        if (!character || !settings) return nullptr;
        AI* ai = character->getAI();
        if (!ai) return nullptr;
        UseableStuff* optimalLabour = nullptr;
        OrdersReceiver* order = character->getOrdersReciever();
        if (!order) return nullptr;
        //std::vector<UseableStuff*> labourCandidates;
        std::vector<std::pair<int, UseableStuff*>> labourCandidates;
        Ownerships* own = nullptr;
        if (settings->getSquad()) own = settings->getSquad()->getOwnerships();
        if (!own) return nullptr;
        TownBase* town = own->_homeTown;
        if (!town && shou && shou->townList) town = shou->townList->getNearestTown(ai->getPosition(), ai->getFaction(), nullptr, nullptr, TOWN_NULL);
        Logger::logDebug(character->displayName + " find Labour To Do", Logger::LABOUR | Logger::AI_TARGETFINDING, true);
        if (town)
        {
            UseableStuff* current = nullptr;
            // research
            // the whole reason I made a custom labor finding logic in the first place
            // the base game BuildingFinder::SpecialFunction doesn't check if the player is currently researching anything
            // so I was getting multiple reports of characters doing research job when there's nothing to research
            if (ou->player && ou->player->technology && ou->player->technology->current.size() > 0)
            {
                lektor<Building*>* researchBuildings = town->findAllBuildingsWithFunction(BF_RESEARCH, character);
                if (researchBuildings)
                {
                    for (int i = 0; i < researchBuildings->size(); ++i)
                    {
                        auto useable = (*researchBuildings)[i]->getUseableStuff();
                        if (!useable) continue;
                        int priority = settings->getLabourPriority(useable);
                        if (priority <= 0) continue;
                        auto& operators = useable->currentOperators;
                        int opCount = operators.size();
                        if (operators.find(character) != operators.end())
                        {
                            current = useable;
                            opCount -= 1;
                        }
                        if (opCount < useable->numOperatorsMax)
                        {
                            labourCandidates.push_back(std::make_pair<int, UseableStuff*>(priority, useable));
                        }
                    }
                }
            }

            BuildingFunction bfs[] = { BF_MINE, BF_REFINERY, BF_CRAFTING, BF_GENERATOR};
            size_t length = sizeof(bfs) / sizeof(bfs[0]);
            for (int i = 0; i < length; ++i)
            {
                auto list = town->findAllBuildingsWithFunction(bfs[i], character);
                if (!list) continue;
                for (int j = 0; j < list->size(); ++j)
                {
                    auto production = list->at(j) ? list->at(j)->getProductionBuilding() : nullptr;
                    if (!production) continue;
                    // auto machinery
                    int priority = settings->getLabourPriority(production);
                    if (priority <= 0) continue;                    
                    if (production->numOperatorsMax <= 0)
                    {
                        labourCandidates.push_back(std::make_pair<int, UseableStuff*>(priority, production));
                        continue;
                    }
                    auto& operators = production->currentOperators;
                    int opCount = operators.size();
                    // don't count yourself
                    if (operators.find(character) != operators.end())
                    {
                        current = production;
                        opCount -= 1;
                    }
                    if (opCount < production->numOperatorsMax)
                    {
                        labourCandidates.push_back(std::make_pair<int, UseableStuff*>(priority, production));
                    }
                }
            }

            // sort labourCandidates by priority
            std::sort(labourCandidates.begin(), labourCandidates.end(), [](const std::pair<int, UseableStuff*>& a, const std::pair<int, UseableStuff*>& b) {
                return a.first > b.first;
            });

            if (current) Logger::logDebug (character->displayName + " is currently working on: " + current->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING);
            StorageBuilding* optimalStorage = nullptr;
            bool takeFromStorage = false;
            bool operateStorage = false;
            optimalLabour = FindOptimalLabourFromList(character, ai, own, labourCandidates, current, settings, optimalStorage, takeFromStorage, operateStorage);
            if (optimalLabour && operateStorage)
            {
                Logger::logDebug(optimalLabour->displayName + " found storage: " + (optimalStorage? optimalStorage->displayName : " backpack"), Logger::LABOUR | Logger::AI_TARGETFINDING);
                if (takeFromStorage)
                {
                    Logger::logDebug(character->displayName + " haul from " + (optimalStorage ? optimalStorage->displayName : " backpack") + " to " + optimalLabour->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING, false);
                    if (optimalStorage) order->addOrder(COLLECT_OUTPUT_RESOURCE, optimalStorage, Ogre::Vector3::ZERO, true, false);
                    order->addOrder(OPERATE_STORAGE, optimalLabour, Ogre::Vector3::ZERO, false, false);
                    //order->addOrder(optimalLabour->numOperatorsMax > 0 ? OPERATE_MACHINERY : OPERATE_AUTOMATIC_MACHINERY, optimalLabour, Ogre::Vector3::ZERO, false, false);
                }
                else if (optimalStorage)
                {
                    Logger::logDebug(character->displayName + " haul from " + optimalLabour->displayName + " to " + optimalStorage->displayName, Logger::LABOUR | Logger::AI_TARGETFINDING, false);
                    order->addOrder(COLLECT_OUTPUT_RESOURCE, optimalLabour, Ogre::Vector3::ZERO, true, false);
                    order->addOrder(OPERATE_STORAGE, optimalStorage, Ogre::Vector3::ZERO, false, false);
                    //order->addOrder(optimalStorage->numOperatorsMax > 0 ? OPERATE_MACHINERY : OPERATE_AUTOMATIC_MACHINERY, optimalStorage, Ogre::Vector3::ZERO, false, false);
                }
            }
            else order->clearOrders();
        }
        else Logger::log("Find labour : no town", Logger::Warning, false);
        return optimalLabour;
    }

    bool (*_NV_couldIOperate_orig)(UseableStuff* thisptr, const hand& h);
    bool _NV_couldIOperate_hook(UseableStuff* thisptr, const hand& h)
    {
        Character* character = h.getCharacter();
        Platoon* squad = nullptr;
        SquadSettingsInfo* settings = nullptr;
        if (character && character->getPlatoon()) squad = character->getPlatoon()->me;
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            OrdersReceiver* order = character->getOrdersReciever();
            Tasker* currentGoal = nullptr;
            //if (order) currentGoal = order->tryToGetCurrentGoal();
            if (order->isInChoosingGoalMode())
            {
                BuildingFunction bf = thisptr->getSpecialFunction();
                if (bf == BF_RESEARCH)
                {
                    if (ou->player && ou->player->technology)
                    {
                        if (ou->player->technology->current.size() == 0) return false;
                    }
                }
                else if (bf == BF_TRAINING)
                {
                    StatsEnumerated stats = thisptr->getStatUsed();
                    //DebugLog(thisptr->displayName + " stats: " + sc::toString(static_cast<int>(stats)));
                    int limit = UtilityT::round(thisptr->getProductionMult());
                    //DebugLog(thisptr->displayName + " production mult: " + sc::toString(productionMult));
                    int charStat = UtilityT::round(character->getStats()->getStat(stats, false));
                    //DebugLog(thisptr->displayName + " max: " + sc::toString(limit) + " " + character->displayName + " stats: " + sc::toString(charStat));
                    if (charStat >= limit)
                    {
                        return false;
                    }
                }
                else if (bf == BF_DOOR)
                {
                    return false;
                }
                ProductionBuilding* production = thisptr->getProductionBuilding();
                if (production)
                {
                    if (production->isProductionFull()) return false;
                    lektor<GameData*> out;
                    production->getResourcesNeededBecauseEmpty(out);
                    if (out.size() > 0) return false;
                }
            }
            // attempt at stopping characters with protect squad/allies goal from using turrets
            if (thisptr->getSpecialFunction() == BF_TURRET)
            {
                if (!settings->getManTurrets())
                {
                    return false;
                }
            }
            
        }
        return _NV_couldIOperate_orig(thisptr, h);
    }

    // prevent the endless loop of one character placing down an intruder and another picking them up before instantly placing them down again
    // I thought it might have something to do with them thinking that the carried body is still inside the town so I added a check
    // not sure how it works really but it just works
    float (*findKOIntruder_town_orig)(AI* thisptr, const hand& _a1, hand& out, bool justAsking);
    float findKOIntruder_town_hook(AI* thisptr, const hand& _a1, hand& out, bool justAsking)
    {
        float score = findKOIntruder_town_orig(thisptr, _a1, out, justAsking);
        if (out && out.getCharacter() && out.getCharacter()->isBeingCarried())
        {
            out.setNull();
            return 0.0;
        }
        return score;
    }

    float (*findDisabledAlly_orig)(AI* thisptr, const hand& in, hand& out, bool justAsking);
    float findDisabledAlly_hook(AI* thisptr, const hand& in, hand& out, bool justAsking)
    {
        float score = findDisabledAlly_orig(thisptr, in, out, justAsking);

        Character* character = nullptr;
        SquadSettingsInfo* settings = nullptr;
        if (thisptr)
        {
            character = thisptr->getCharacter();
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(thisptr->getPlatoon());
        }
        if (settings && settings->isEnabled())
        {
            if (settings->getRescueOwnSquadOnly())
            {
                if (out && out.getCharacter())
                {
                    Character* target = out.getCharacter();
                    Platoon* targetPlatoon = nullptr;
                    if (target->getPlatoon()) targetPlatoon = target->getPlatoon()->me;
                    if (thisptr->getPlatoon() != targetPlatoon)
                    {
                        out.setNull();
                        return 0.0;
                    }
                }
            }
        }

        return score;
    }

    float (*findSomebodyToLoot_orig)(AI* thisptr, const hand& in, hand& out, bool justAsking);
    float findSomebodyToLoot_hook(AI* thisptr, const hand& in, hand& out, bool justAsking)
    {
        float score = findSomebodyToLoot_orig(thisptr, in, out, justAsking);

        Character* character = nullptr;
        SquadSettingsInfo* settings = nullptr;
        if (thisptr)
        {
            character = thisptr->getCharacter();
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(thisptr->getPlatoon());
        }
        if (settings && settings->isEnabled())
        {
            if (out && out.getCharacter())
            {
                Character* target = out.getCharacter();
                Faction* faction = target->getFaction();
                Faction* myFaction = thisptr->getPlatoon()->getFaction();
                // use similar logic to how the game choose whether to show normal loot cursor or red loot cursor
                // can be found in PlayerInterface::characterSelected RVA: 0x7FA870 for steam
                // ignore if own faction
                if (!faction)
                {
                    out.setNull();
                    return 0.0;
                }

                if (faction == thisptr->getPlatoon()->getFaction())
                {
                    out.setNull();
                    return 0.0;
                }
                // check other condition if is a real faction
                if (!faction->isNotARealFaction())
                {
                    if (character->isEnemy(target, true))
                    {
                        if (!target->isDead() && !target->isUnconcious())
                        {
                            out.setNull();
                            return 0.0;
                        }
                        if (target->isAnimal())
                        {
                            if (!settings->getDoAnimalLooting())
                            {
                                out.setNull();
                                return 0.0;
                            }
                        }
                    }
                }
            }
        }
        return score;
    }

    float (*findMineToWorkAt_orig)(AI* thisptr, const hand& in, hand& out, bool justAsking);
    float findMineToWorkAt_hook(AI* thisptr, const hand& in, hand& out, bool justAsking)
    {
        Character* character = nullptr;
        SquadSettingsInfo* settings = nullptr;
        if (thisptr)
        {
            character = thisptr->getCharacter();
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(thisptr->getPlatoon());
        }
        if (settings && settings->isEnabled())
        {
            if (settings->isRestTime())
            {
                out.setNull();
                return 0.0;
            }
            if (character)
            {
                out = FindLabourToDo(character, settings);
                if (out)
                {
                    return 1.0;
                }
                else return 0.0;
            }
        }

        return findMineToWorkAt_orig(thisptr, in, out, justAsking);
    }

    float (*runTargetFinder_orig)(AI::AIResultsCacher* thisptr, float (AI::* func)(const hand&, hand&, bool), const TaskMatch& key, hand& out);
    float runTargetFinder_hook(AI::AIResultsCacher* thisptr, float (AI::* func)(const hand&, hand&, bool), const TaskMatch& key, hand& out)
    {
        Character* character = nullptr;
        SquadSettingsInfo* settings = nullptr;
        AI* ai = nullptr;
        if (thisptr) ai = thisptr->ai;
        if (ai && ai->getPlatoon())
        {
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(ai->getPlatoon());
            character = ai->getCharacter();
        }

        if (settings && settings->isEnabled() && character)
        {
            TaskType type = key.key();
            //Logger::log("RuntargetFind TaskType: " + sc::toString(static_cast<int>(type)), Logger::Info, true);
            if (type == GO_HOME_AND_GO_TO_BED || type == FIND_BED_AND_PUT_IN)
            {
                out = FindOptimalBed(character, settings->getUsePaidBeds());
                if (out) return 1.0;
                else return 0.0;
            }

        }
        float score = runTargetFinder_orig(thisptr, func, key, out);

        if (settings && settings->isEnabled() && character)
        {
            TaskType type = key.key();
            if (type == FIND_AND_RESCUE || type == FIND_AND_RESCUE_IF_THERES_BEDS || type == FIND_AND_RESCUE_LEADER)
            {
                if (out)
                {
                    Blackboard* bb = character->getBlackboard();
                    if (bb)
                    {
                        if (bb->currentPackage && bb->currentPackage->key == SIG_WANDERING_TOWN_TO_TOWN)
                        {
                            Character* target = out.getCharacter();
                            if (target && target->getPlatoon() && target->getPlatoon()->me != settings->getSquad())
                            {
                                out.setNull();
                                return 0.0;
                            }
                        }
                    }
                }
            }
            //Logger::log("EndRuntargetFind", Logger::Info, true);
        }
        return score;
    }

    // AITaskSytem::periodicUpdate is where most of stuffs related to the AI goals happens
    // things like AITaskSytem::chooseGoal runGoals runGOAP setcurrentGoal currentActionChecks etc.
    // it's called by AI::periodicUpdate

    void (*periodicUpdate_orig)(AITaskSytem* thisptr, float time);
    void periodicUpdate_hook(AITaskSytem* thisptr, float time)
    {
        Character* character = nullptr;
        SquadSettingsInfo* settings = nullptr;
        PlayerInterface* pi = nullptr;
        Faction* faction = nullptr;
        Platoon* platoon = nullptr;
        Tasker* currentGoal = nullptr;
        bool resetDuration = false;
        if (thisptr)
        {
            character = thisptr->character;
            currentGoal = thisptr->tryToGetCurrentGoal();
        }
        if (character && character->getPlatoon()) platoon = character->getPlatoon()->me;
        if (platoon) settings = SquadAutonomySettings::getSingleton().getSquadSettings(platoon);

        if (settings && settings->isEnabled())
        {
            //Logger::log("PeriodicUpdate", Logger::Info, true);

            // TaskData duration is used here
            // specifically in the setCurrentGoal function where the durationMin and durationFuzz are used to calculate goalExpiryTime
            TaskData* data = taskTypetaskData->find(RELAX_IN_TOWN_PACKAGE)->second;
            data->setDurationBased(1.0, 4.0, false);
            data = taskTypetaskData->find(GO_HOME_AND_GO_TO_BED)->second;
            data->setDurationBased(4.0, 4.0, false);
            data = taskTypetaskData->find(PATROL_TOWN)->second;
            data->setDurationBased(0.5, 2.0, true);

            // set work building as home outside of rest time, with normal home building as fallback
            Blackboard* bb = platoon->getBlackboard();
            BlackboardSignalFunctions sig = SIGNAL_NONE;
            if (bb && bb->getCurrentPackage())
            {
                sig = bb->getCurrentPackage()->key;
                // from testing seems like a package only use its own signal and ignore inherit ones
                /*
                auto packages = bb->packagesMain;
                for (auto iter = packages.begin(); iter != packages.end(); ++iter)
                {
                    auto packages = iter->second;
                    DebugLog("packages count: " + sc::toString(packages.size()));
                    for (int i = 0; i < packages.size(); ++i)
                    {
                        DebugLog("signal: " + sc::toString(static_cast<int>(packages[i]->key)));
                    }
                }
                */
            }
            if (sig != SIGNAL_NONE && sig != SIG_AT_HOME_TOWN)
            {
                SetNearestFriendlyTownAsHome(platoon);
            }
            else
            {
                if (settings->isRestTime())
                {
                    if (!settings->assignSquadHome(true))
                    {
                        SetNearestFriendlyTownAsHome(platoon);
                    }
                }
                else
                {
                    if (!settings->assignSquadHome(false))
                    {
                        if (!settings->assignSquadHome(true))
                        {
                            SetNearestFriendlyTownAsHome(platoon);
                        }
                    }
                }
            }
            if (gui->getSelectedPlayerCharacter() == character)
            {
                if (platoon->getOwnerships()->_homeBuilding) Logger::logDebug(character->displayName + " home: " + platoon->getOwnerships()->_homeBuilding.getBuilding()->displayName, 0, true);
                if (platoon->getOwnerships()->_homeTown) Logger::logDebug(character->displayName + " town: " + platoon->getOwnerships()->_homeTown->displayName);
                if (character->getStateBroadcast()->homeBuilding) Logger::logDebug(character->displayName + " state home: " + character->getStateBroadcast()->homeBuilding.getBuilding()->displayName, 0, true);
                if (character->getStateBroadcast()->currentTownLocation) Logger::logDebug(character->displayName + " state current town: " + character->getStateBroadcast()->currentTownLocation->displayName, 0, true);
                if (bb->getCurrentTownLocation()) Logger::logDebug(character->displayName + " bb town: " + bb->getCurrentTownLocation()->displayName, 0, true);
            }
            // the part that makes everything work
            // basically many of the task scoring/target finding functions have a faction->isPlayer check
            // in many cases if faction->isPlayer is true, it'll just return 0.0/nullptr and do nothing
            // for example the man_the_gate task or the go_home_go_to_sleep task wouldn't do anything if faction->isPlayer is true
            // so what we do is we set isPlayer (PlayerInterface) to null for the duration of AITaskSystem periodic update
            // however there are some AI goal/tasks that only works with faction->isPlayer = true like isHungry check, auto sleep, auto ditch item
            // so we'll assign isPlayer back from time to time
            faction = character->getFaction();
            if (!thisptr->hasPlayerOrders())
            {
                if (faction)
                {
                    faction->isPlayer = nullptr;
                }
            }
            //DebugLog("End PeriodicUpdate");
        }
        /*========Orig Function=======*/
        periodicUpdate_orig(thisptr, time);
        /*========Orig Function=======*/
        if (settings && settings->isEnabled())
        {
            RevertTaskDuration(RELAX_IN_TOWN_PACKAGE);
            RevertTaskDuration(GO_HOME_AND_GO_TO_BED);
            RevertTaskDuration(PATROL_TOWN);
            if (faction && !faction->isPlayer) faction->isPlayer = settings->getPlayerInterface();
            //Logger::log("End periodUpdate", Logger::Info, true);
        }
    }

    // this deals with shift+click jobs and some auto tasks like auto-ditch, auto-sit found in the AI tab (see PlayerInterface::AIOptions)
    // the part dealing with auto-task is gated behind urgentOnes check (they aren't considered urgent)
    void (*choosePermaJob_orig)(AITaskSytem* thisptr, std::map<float, Tasker*, std::less<float>, Ogre::STLAllocator<std::pair<float const, Tasker*>, Ogre::GeneralAllocPolicy > >& orderedGoals, TaskMatch& alreadyHasGoal, bool urgentOnes, bool _jobsEnabled);
    void choosePermaJob_hook(AITaskSytem* thisptr, std::map<float, Tasker*, std::less<float>, Ogre::STLAllocator<std::pair<float const, Tasker*>, Ogre::GeneralAllocPolicy > >& orderedGoals, TaskMatch& alreadyHasGoal, bool urgentOnes, bool _jobsEnabled)
    {
        //non-urgent are autosit autosleep autoditch etc.
        Character* character = nullptr;
        if (thisptr) character = thisptr->character;
        SquadSettingsInfo* settings = nullptr;
        Platoon* platoon = nullptr;
        Faction* faction = nullptr;
        bool origAutoSit = false;
        bool origDitchItem = false;
        if (character && character->getPlatoon()) platoon = character->getPlatoon()->me;
        if (platoon)
        {
            faction = platoon->getFaction();
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(platoon);
        }
        if (settings && settings->isEnabled())
        {
            //Logger::log("PermaJob", Logger::Info, true);
            // deal with auto-tasks
            if (!urgentOnes)
            {
                // give back PlayerInterface so auto-task can do it things
                // autoSit creates Tasker with TaskType SIT_AROUND (275) which is the player-oriented version of STAY_IN_HOME
                // set autoSit = false because STAY_IN_HOME is already in most packages 
                // not sure if there's any problem with leaving it as is though. Maybe TODO: remove this?
                // also not sure if SIT_AROUND is better than STAY_IN_HOME. will have to do a more through comparison
                // UPDATE: removing this messes with some ai goal like guarding where they will keep going back and forth
                if (faction && settings->getPlayerInterface())
                {
                    faction->isPlayer = settings->getPlayerInterface();
                    origAutoSit = faction->isPlayer->aiOptions.autoSit;
                    faction->isPlayer->aiOptions.autoSit = false;
                    origDitchItem = faction->isPlayer->aiOptions.autoDitchItems;
                    if (settings->hasTask(DITCH_ALL_RESOURCES) || settings->hasTask(PUT_LOOT_IN_STORAGE))
                    {
                        faction->isPlayer->aiOptions.autoDitchItems = false;
                    }
                }
            }

            if (settings->isRestTime())
            {
                _jobsEnabled = false;
            }

        }
        /*========Orig Function=======*/
        choosePermaJob_orig(thisptr, orderedGoals, alreadyHasGoal, urgentOnes, _jobsEnabled);
        /*========Orig Function=======*/

        if (settings && settings->isEnabled())
        {
            // gives faction the playerInterface back so the character can function properly (receive player order, hunger decay etc.)
            if (faction && faction->isPlayer && settings->getPlayerInterface())
            {
                faction->isPlayer->aiOptions.autoSit = origAutoSit;
                faction->isPlayer->aiOptions.autoDitchItems = origDitchItem;
                faction->isPlayer = nullptr;
            }
            //Logger::log("End PermaJob", Logger::Info, true);
            /*if (settings && settings->isEnabled())
            {
                auto currentGoals = thisptr->orderedGoals;
                if (currentGoals.size() > 0)
                {
                    for (auto it = currentGoals.begin(); it != currentGoals.end(); ++it)
                    {
                        if (it->second)
                        {
                            DebugLog("After Choose PermaJob: " + it->second->getDescription() + " score: " + sc::toString(it->first));
                        }
                    }
                }
            }*/
        }
    }
    
    // to end certain action when it's the start/end of work hour
    void (*currentActionChecks_orig)(AITaskSytem* thisptr);
    void currentActionChecks_hook(AITaskSytem* thisptr)
    {
        currentActionChecks_orig(thisptr);
        Character* character = nullptr;
        SquadSettingsInfo* settings = nullptr;
        Platoon* platoon = nullptr;
        Tasker* currentAction = thisptr->tryToGetCurrentGoal();
        if (thisptr)  character = thisptr->character;
        if (character && character->getPlatoon()) platoon = character->getPlatoon()->me;
        if (platoon) settings = SquadAutonomySettings::getSingleton().getSquadSettings(platoon);
        if (settings && settings->isEnabled())
        {
            if (currentAction)
            {
                TaskType type = currentAction->key();

                //is player order?
                if (thisptr->hasPlayerOrder(type)) return;

                //Logger::log("CurrentActionChecks TaskType: " + sc::toString(static_cast<int>(type)), Logger::Info, true);
                if (type == MAN_A_TURRET || type == MAN_A_TURRET_ON_BUILDING || type == MAN_THE_GATE || type == AUTO_LABOURING_MINES ||
                    type == STAND_AT_GUARD_NODE_HOMEBUILDING_INDOORS_ONLY || type == STAND_AT_GUARD_NODE_HOMEBUILDING_IN_OUT ||
                    type == STAND_AT_GUARD_NODE_HOMETOWN_OUTSIDE || type == REPAIR || type == BUILD)
                {
                    if (settings->isRestTime())
                    {
                        thisptr->clearCurrentGoal(true);
                        return;
                    }
                }
                if (type == GO_HOME_AND_GO_TO_BED)
                {
                    bool wakeup = true;
                    if (settings->getRestUntilHealed())
                    {
                        MedicalSystem* medical = character->getMedical();
                        RaceData* race = character->getRace();
                        if (race && !race->robot && medical && medical->restedState < settings->getHealedThresholdP() && medical->scoreFirstAidNeed(false) < 0.1)
                        {
                            wakeup = false;
                        }
                    }
                    if (settings->getDoSleep() && settings->isRestTime())
                    {
                        wakeup = false;
                    }
                    if (wakeup)
                    {
                        thisptr->clearCurrentGoal(true);
                        return;
                    }
                }
                //Logger::log("CurrentActionChecks End", Logger::Info, true);
            }
        }
    }

    void (*chooseGoal_orig)(AITaskSytem* thisptr, bool timedLockOnCurrentGoal);
    void chooseGoal_hook(AITaskSytem* thisptr, bool timedLockOnCurrentGoal)
    {
        Character* character = nullptr;
        SquadSettingsInfo* settings = nullptr;
        Platoon* platoon = nullptr;
        if (thisptr)  character = thisptr->character;
        if (character && character->getPlatoon()) platoon = character->getPlatoon()->me;
        if (platoon) settings = SquadAutonomySettings::getSingleton().getSquadSettings(platoon);
        if (settings && settings->isEnabled())
        {
            //Logger::log("chooseGoal", Logger::Info, true);

        }
        /*========Orig Function=======*/
        chooseGoal_orig(thisptr, timedLockOnCurrentGoal);
        /*========Orig Function=======*/
        if (settings && settings->isEnabled())
        {
            //Logger::log("chooseGoal End", Logger::Info, true);
        }
    }

    void (*clearCurrentGoal_orig)(OrdersReceiver* thisptr, bool force);
    void clearCurrentGoal_hook(OrdersReceiver* thisptr, bool force)
    {
        Character* character = nullptr;
        SquadSettingsInfo* settings = nullptr;
        Platoon* platoon = nullptr;
        if (thisptr) character = thisptr->me;
        if (character && character->getPlatoon()) platoon = character->getPlatoon()->me;
        if (platoon) settings = SquadAutonomySettings::getSingleton().getSquadSettings(platoon);
        if (settings && settings->isEnabled())
        {
            //Log("Clear current goal");
            auto currentGoal = thisptr->tryToGetCurrentGoal();
            if (currentGoal)
            {
                TaskType type = currentGoal->key();

                // prevent wandering squad from stopping its goal when given an order by player
                // a better way might be to rerun the goal when interrupted but I'm not sure how I want to go about it
                if (type == WANDERING_TRADER ||
                    type == TRAVEL_TO_TARGET_TOWN || type == TRAVEL_TO_TARGET_TOWN_FAST || type == TRAVEL_TO_TARGET_PACKAGE)
                {
                    return;
                }
                //Log("End Clear current goal");
            }
        }
        /*========Orig Function=======*/
        clearCurrentGoal_orig(thisptr, force);
        /*========Orig Function=======*/
    }

    // Another place where TaskData duration is used
    // it checks TaskData->isDurationBased/endsAfterTime (I don't remember which one) and ends the task if it's true
    // also use this for updating gate timer cause why not
    void (*update4Frame_orig)(AITaskSytem* thisptr, Ogre::Vector3 position, float time);
    void update4Frame_hook(AITaskSytem* thisptr, Ogre::Vector3 position, float time)
    {
        Character* character = nullptr;
        SquadSettingsInfo* settings = nullptr;
        Platoon* platoon = nullptr;
        if (thisptr)
        {
            character = thisptr->character;
        }
        if (character && character->getPlatoon()) platoon = character->getPlatoon()->me;
        if (platoon)
        {
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(platoon);
        }
        if (settings && settings->isEnabled())
        {
            //Logger::log("update4Frame", Logger::Info, true);
            TaskData* data = taskTypetaskData->find(RELAX_IN_TOWN_PACKAGE)->second;
            data->setDurationBased(1.0, 4.0, false);
            data = taskTypetaskData->find(GO_HOME_AND_GO_TO_BED)->second;
            data->setDurationBased(4.0, 4.0, false);
            data = taskTypetaskData->find(PATROL_TOWN)->second;
            data->setDurationBased(0.5, 2.0, true);

            // TODO?: move to a more relevant time-related function
            if (settings->getCloseGate())
            {
                auto currentTask = thisptr->getCurrentGoal();
                if (currentTask && currentTask.key() == MAN_THE_GATE && closeGateTimerOn)
                {
                    closeGateCDTimer -= time;
                    Logger::logDebug("Close Gate Timer: " + sc::toString(closeGateCDTimer), Logger::GUARD, true);
                }
            }
        }
        /*========Orig Function=======*/
        update4Frame_orig(thisptr, position, time);
        /*========Orig Function=======*/
        if (settings && settings->isEnabled())
        {
            RevertTaskDuration(RELAX_IN_TOWN_PACKAGE);
            RevertTaskDuration(GO_HOME_AND_GO_TO_BED);
            RevertTaskDuration(PATROL_TOWN);
        }
    }

    void RevertTaskDuration(TaskType type)
    {
        TaskData* data = taskTypetaskData->find(type)->second;
        if (taskTypeOrigDataDuration.find(type) != taskTypeOrigDataDuration.end())
        {
            //DebugLog("Reverting Duration!");
            auto orig = taskTypeOrigDataDuration.find(type)->second;
            data->durationMin = orig->durationMin;
            data->durationFuzz = orig->durationFuzz;
            data->isDurationBased = orig->isDurationBased;
            data->endsAfterTime = orig->endsAfterTime;
        }
    }

// for letting characters with MAN_THE_GATE and STAND_AT_GUARD_NODE_HOMEBUILDING_IN_OUT goal stay inside the gate and closing the gate
// this is the most hacky part of all imo
// mostly because Task_XXX classes aren't added in KenshiLib yet so there's a lot of guessing involved
// usableNode and locationNode classes are also much needed for dealing with STAND_AT_GUARD_NODE_HOMEBUILDING_IN_OUT node targetting
#pragma region MAN THE GATE target fix
    
    // vfunction9
    // it presumably get the gate position and return it through val
    void (*Task_MoveToDoor_Gate_ChooseSide_gatePosition_orig)(Tasker* thisptr, Ogre::Vector3& val, CharBody* body);
    void Task_MoveToDoor_Gate_ChooseSide_gatePosition_hook(Tasker* thisptr, Ogre::Vector3& val, CharBody* body)
    {
        Platoon* squad = nullptr;
        Character* character = nullptr;
        if (body) character = body->getCharacter();
        if (character && character->getPlatoon()) squad = character->getPlatoon()->me;
        SquadSettingsInfo* settings = nullptr;
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            Ownerships* own = squad->getOwnerships();
            // the orig function checks if subject->itemType is NULL_ITEM (11) to update one of its member (probably the target?)
            // not sure if .setNull() also set the itemType to NULL_ITEM as I couldn't find anything at its address (should take a look while exe is running some day)
            // might be a better idea to just do itemType = 11; but idk
            thisptr->subject.setNull();
            if (own)
            {
                thisptr->subject = own->_homeBuilding;
                if (own->_homeBuilding)
                {
                    destGate = own->_homeBuilding.getBuilding();
                }
            }
        }
        Task_MoveToDoor_Gate_ChooseSide_gatePosition_orig(thisptr, val, body);
    }

    // vfunction3
    // called from Character::threadedUpdate() (same with others Task_xxx vfunction3)
    // Character::threadedUpdate() calls CharBody::update(float time) which get replaced by Task_XXX vfunction3 when having certain AI goals
    // seems like all this one does making the character faces outward with CharMovement->faceDirection(gateFacingOutDirection)
    void (*Task_ManTheGate_Update_orig)(Tasker* thisptr, CharBody* body);
    void Task_ManTheGate_Update_hook(Tasker* thisptr, CharBody* body)
    {
        /*if (thisptr->subject && thisptr->subject.getBuilding())
        {
            DebugLog("Gate subject: " + thisptr->subject.getBuilding()->displayName);
        }
        if (body && body->getCharacter() && body->getCharacter()->getOwnerships())
        {
            Ownerships* own = body->getCharacter()->getPlatoon()->me->getOwnerships();
            if (own && own->_homeBuilding && own->_homeBuilding.getBuilding())
            {
                DebugLog("Home: " + own->_homeBuilding.getBuilding()->displayName);
            }
        }*/
        Task_ManTheGate_Update_orig(thisptr, body);
    }

    // as there are too many unknowns I chose to hook into this and just change the destination when stayInsideGate is true instead
    void (*_NV_setDestination_orig)(CharMovement* thisptr, const Ogre::Vector3& dest, UpdatePriority priority, bool notVertical);
    void _NV_setDestination_hook(CharMovement* thisptr, const Ogre::Vector3& dest, UpdatePriority priority, bool notVertical)
    {
        Platoon* squad = nullptr;
        Character* character = thisptr->getCharacter();
        if (character && character->getPlatoon()) squad = character->getPlatoon()->me;
        SquadSettingsInfo* settings = nullptr;
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            Tasker* currentTask = nullptr;
            OrdersReceiver* order = character->getOrdersReciever();
            if (order) currentTask = order->tryToGetCurrentGoal();
            if (currentTask)
            {
                TaskType key = currentTask->key();

                // for STAND_AT_GUARD_NODE_HOMEBUILDING_IN_OUT I just move the dest inward
                // but this leads to a problem where since they aren't really at the locationNode they are assigned
                // the node won't be considered occupied and so multiple characters can choose the same one and end up with the same destination
                // probably a good idea to wait for useableNode and locationNode to be added to KenshiLib before messing with this further

                if (key == STAND_AT_GUARD_NODE_HOMEBUILDING_IN_OUT)
                {
                    Building* guardTarget = nullptr;
                    Ownerships* own = squad->getOwnerships();
                    if (own && own->_homeBuilding) guardTarget = own->_homeBuilding.getBuilding();
                    if (guardTarget)
                    {
                        //DebugLog("Static Guard: " + guardTarget->displayName);
                        //currentTask->subject = guardTarget;
                        DoorStuff* door = guardTarget->getDoor();
                        if (door)
                        {
                            Ogre::Vector3 doorPos = door->getDoorPosition();
                            if (settings->getStayInsideGate())
                            {
                                Ogre::Vector3 doorInside = door->getDoorPosInside_extraFarIn(4.0);
                                Ogre::Vector3 displace = doorInside - doorPos;
                                Ogre::Vector3 newPos = dest + displace;
                                currentTask->setLocation(newPos);
                                _NV_setDestination_orig(thisptr, newPos, priority, notVertical);
                                return;
                            }
                        }
                    }
                }

                // for MAN_THE_GATE I use the destGate gotten from Task_ManTheGate_FindGate
                if (key == MAN_THE_GATE)
                {
                    if (destGate)
                    {
                        DoorStuff* door = destGate->getDoor();
                        destGate = nullptr;
                        if (door)
                        {
                            Ogre::Vector3 doorPos = settings->getStayInsideGate() ? door->getDoorPosInside_extraFarIn(2.0) : door->getDoorPosOutside();
                            currentTask->setLocation(doorPos);
                            _NV_setDestination_orig(thisptr, doorPos, priority, notVertical);
                            return;
                        }
                    }
                }
            }
        }
        destGate = nullptr;
        _NV_setDestination_orig(thisptr, dest, priority, notVertical);
    }

    // this is called by vfunction3 (which I named _update) earlier
    // it gave back the door of the target building I think
    Building* (*Task_ManTheGate_FindGate_orig)(Tasker* thisptr, Character* character, hand subject);
    Building* Task_ManTheGate_FindGate_hook(Tasker* thisptr, Character* character, hand subject)
    {
        Platoon* squad = nullptr;
        if (character->getPlatoon()) squad = character->getPlatoon()->me;
        SquadSettingsInfo* settings = nullptr;
        
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            //DebugLog("ManTheGate FIND GATE");
            Ownerships* own = squad->getOwnerships();
            Building* home = nullptr;
            TownBase* town = nullptr;
            if (own && own->_homeBuilding)
            {
                home = own->_homeBuilding.getBuilding();
            }
            lektor<Building*> gates;
            //thisptr->subject = nullptr;
            subject.setNull();
            thisptr->subject.setNull();
            if (home)
            {
                subject = home->getHandle();
                thisptr->subject = home->getHandle();
            }
        }

        auto gate = Task_ManTheGate_FindGate_orig(thisptr, character, subject);

        if (settings && settings->isEnabled())
        {
            destGate = gate;
        }
        return gate;
    }

    // the way I'm doing it by changing the dest of setDestination makes this check fail
    // I think it's something to do with stateType but not sure
    bool (*_isRequirementsComplete_orig)(TaskData* thisptr, AI* ai, const hand& target, const Ogre::Vector3& location, hand& subTarget, bool autoTargetFinder, StateType& failedOn);
    bool _isRequirementsComplete_hook(TaskData* thisptr, AI* ai, const hand& target, const Ogre::Vector3& location, hand& subTarget, bool autoTargetFinder, StateType& failedOn)
    {
        Platoon* squad = ai->getPlatoon();
        SquadSettingsInfo* settings = nullptr;
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            Character* character = ai->getCharacter();
            if (thisptr)
            {
                TaskType key = thisptr->key;
                if (key == MAN_THE_GATE || (key == STAND_AT_GUARD_NODE_HOMEBUILDING_IN_OUT && settings->getStayInsideGate()))
                {
                    // idk how this works
                    // from what I can tell, it keeps returning false because something about Task StateType requirement failing
                    // some seemingly relevant functions and variables: AI::stateIsTrue, a function at 0x61e990, variable DAT_141e45450
                    //CharMovement* movement = nullptr;
                    //if (character) movement = character->getMovement();
                    if (character->pos.squaredDistance(location) <= 25.0f)
                    //if (movement && movement->isDestinationReached())
                    {
                        return true;
                    }
                    else return false;
                }
            }
        }
        return _isRequirementsComplete_orig(thisptr, ai, target, location, subTarget, autoTargetFinder, failedOn);
    }

    // prevent automatically open door when getCloseGate is true *unless it's a player order
    void (*Task_OpenDoor_StartAction_orig)(Tasker* thisptr, CharBody* body);
    void Task_OpenDoor_StartAction_hook(Tasker* thisptr, CharBody* body)
    {
        Platoon* squad = nullptr;
        Character* character = nullptr;
        if (body) character = body->getCharacter();
        if (character && character->getPlatoon()) squad = character->getPlatoon()->me;
        SquadSettingsInfo* settings = nullptr;
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            OrdersReceiver* order = character->getOrdersReciever();
            if (order)
            {
                Tasker* currentGoal = order->tryToGetCurrentGoal();
                Building* targetBuilding = nullptr;
                if (thisptr) targetBuilding = thisptr->subject.getBuilding();
                DoorStuff* door = targetBuilding ? targetBuilding->getDoor() : nullptr;
                if (door && !order->hasPlayerOrder(OPEN_DOOR) && (door->isLocked() || door->isGate()))
                {
                    //DebugLog("Open Door");
                    return;
                }
            }
            /*if (settings->getCloseGate())
            {
                OrdersReceiver* order = character->getOrdersReciever();
                if (order)
                {
                    Tasker* currentGoal = order->tryToGetCurrentGoal();
                    if (currentGoal && currentGoal->key() == MAN_THE_GATE && !order->hasPlayerOrder(OPEN_DOOR))
                    {
                        //DebugLog("Open Door");
                        return;
                    }
                }
            }*/
        }
        Task_OpenDoor_StartAction_orig(thisptr, body);
    }
    
    // prevent automatically open door when getCloseGate is true *unless it's a player order
    // TODO: prevent the gate opening trigger for MAN_THE_GATE task in the first place
    void (*Task_OpenDoor_Update_orig)(Tasker* thisptr, CharBody* body);
    void Task_OpenDoor_Update_hook(Tasker* thisptr, CharBody* body)
    {
        Platoon* squad = nullptr;
        Character* character = nullptr;
        if (body) character = body->getCharacter();
        if (character && character->getPlatoon()) squad = character->getPlatoon()->me;
        SquadSettingsInfo* settings = nullptr;

        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            OrdersReceiver* order = character->getOrdersReciever();
            if (order)
            {
                Tasker* currentGoal = order->tryToGetCurrentGoal();
                Building* targetBuilding = nullptr;
                if (thisptr) targetBuilding = thisptr->subject.getBuilding();
                DoorStuff* door = targetBuilding ? targetBuilding->getDoor() : nullptr;
                if (door && !order->hasPlayerOrder(OPEN_DOOR) && (door->isLocked() || door->isGate()))
                {
                    //DebugLog("Open Door");
                    return;
                }
            }
            /*
            if (settings->getCloseGate())
            {
                OrdersReceiver* order = character->getOrdersReciever();
                if (order)
                {
                    Tasker* currentGoal = order->tryToGetCurrentGoal();
                    if (currentGoal && currentGoal->key() == MAN_THE_GATE && !order->hasPlayerOrder(OPEN_DOOR))
                    {
                        //DebugLog("Open Door");
                        return;
                    }
                }
            }
            */
        }
        Task_OpenDoor_Update_orig(thisptr, body);
    }

    // hooked here so we can add our own actions after task_xxx update finished
    void (*_NV_threadedUpdate_orig)(Character* thisptr);
    void _NV_threadedUpdate_hook(Character* thisptr)
    {
        /*if (thisptr && gui->getSelectedPlayerCharacter() && gui->getSelectedPlayerCharacter().getCharacter() == thisptr)
        {
            AITaskSytem* order = thisptr->ai->getTaskSystem();
            CharBody* body = thisptr->getBody();
            Tasker* currentAction = nullptr;
            if (body)
            {
                currentAction = body->getCurrentAction();
            }
            if (currentAction)
            {
                Logger::log(thisptr->displayName + " current action task: " + sc::toString(static_cast<int>(currentAction->key())), Logger::Debug, true);
                if (currentAction->subject && currentAction->subject.getRootObject())
                {
                    Logger::log("subject: " + currentAction->subject.getRootObject()->displayName, Logger::Debug, true);
                    Logger::log("subject location: " + sc::toString(currentAction->subject.getRootObject()->getPosition()), Logger::Debug, true);
                }
                Logger::log("location: " + sc::toString(currentAction->getLocation()), Logger::Debug, true);
                if (currentAction->key() == OPERATE_STORAGE)
                {
                    DebugLog("Operate storage action!");
                }
            }
        }*/

        Platoon* squad = nullptr;
        if (thisptr && thisptr->getPlatoon()) squad = thisptr->getPlatoon()->me;
        SquadSettingsInfo* settings = nullptr;
        Tasker* currentTask = nullptr;
        Tasker* currentOrder = nullptr;
        Tasker* currentAction = nullptr;
        TaskRepertoire* repertoire = nullptr;
        AITaskSytem* taskSystem = nullptr;
        CharBody * body = nullptr;
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            taskSystem = thisptr->ai->getTaskSystem();
            body = thisptr->getBody();
            if (body)
            {
                currentAction = body->getCurrentAction();
            }
            if (taskSystem)
            {
                currentTask = taskSystem->tryToGetCurrentGoal();
                if (taskSystem->aiImplementation) repertoire = taskSystem->aiImplementation->taskRepertoire;
            }
            if (currentAction)
            {
                TaskType actionKey = currentAction->key();
                if (actionKey == COLLECT_OUTPUT_RESOURCE || actionKey == OPERATE_STORAGE || actionKey == DITCH_ALL_RESOURCES || actionKey == PUT_LOOT_IN_STORAGE)
                {
                    lockedEquippedItems = true;
                    // TODO: memorize items that are added while locked and allow those to be transferred
                }
            }
        }
        _NV_threadedUpdate_orig(thisptr);
        
        lockedEquippedItems = false;
        if (currentTask)
        {
            TaskType key = currentTask->key();
            if (key == MAN_THE_GATE || key == STAND_AT_GUARD_NODE_HOMEBUILDING_IN_OUT)
            {
                //DebugLog("ManTheGate");
                //const TaskData* taskData = currentTask->getTaskData();
                //if (taskData) DebugLog("Man The Gate Permajob Associate: " + sc::toString(taskData->getPermaJobType()) + ", " + sc::toString(taskData->getPermaJobAssociation()) + ", " + sc::toString(taskData->getPermaJobAssociation_secondary()));
                Building* gate = nullptr;
                if (squad->getOwnerships() && squad->getOwnerships()->_homeBuilding) gate = squad->getOwnerships()->_homeBuilding.getBuilding();
                DoorStuff* door = nullptr;
                if (gate)
                {
                    door = gate->getDoor();
                }
                if (door)
                {
                    //currentTask->subject = gate->getHandle();
                    //currentTask->setLocation(gate->pos);
                    if (door->isDamaged())
                    {
                        // create Tasker with GOAPTaskMgr::createNewTask because you can set start time and end time
                        // the tasker created doesn't seem to work with AITaskSytem::setCurrentGoal nor _forcedSetCurrentAction
                        Tasker* newTask = GOAPTaskMgr_createNewTask(taskSystem->aiImplementation->taskRepertoire, 
                            REPAIR, door, currentTask->priority, currentTask->weight, door->getPosition(), settings->getStartWorkTime(), settings->getEndWorkTime());
                        if (body) body->setCurrentAction(newTask);
                        //order->addOrder(REPAIR, door, door->pos, true, false);
                        //order->getFirstOrder()->startTime = settings->getStartWorkTime();
                        //order->getFirstOrder()->endTime = settings->getEndWorkTime();
                    }
                    else if (key == MAN_THE_GATE && settings->getCloseGate())
                    {

                        bool isInsideGate = true;
                        if (settings->getStayInsideGate() && squad->activePlatoon)
                        {
                            for (auto it = squad->activePlatoon->things.begin(); it != squad->activePlatoon->things.end(); ++it)
                            {
                                Character* obj = reinterpret_cast<Character*>(*it);
                                if (obj->amInsideTownWalls() == 0)
                                {
                                    isInsideGate = false;
                                    break;
                                }
                            }
                        }
                        //DebugLog("IsInsideGate: " + sc::toString(isInsideGate));
                        if (isInsideGate)
                        {
                            if (door->getDoorState() == DOORSTATE_OPEN)
                            {
                                //DebugLog("Closing GATE");
                                if (!closeGateTimerOn)
                                {
                                    closeGateTimerOn = true;
                                    closeGateCDTimer = closeGateCD;
                                }
                                else if (closeGateCDTimer <= 0.0)
                                {
                                    //Tasker* newTask = GOAPTaskMgr_createNewTask(order->aiImplementation->taskRepertoire, CLOSE_DOOR, door, currentTask->priority, currentTask->weight, door->getPosition(), settings->getStartWorkTime(), settings->getEndWorkTime());
                                    //if (body) body->setCurrentAction(newTask);
                                    taskSystem->addOrder(CLOSE_DOOR , door, door->pos, true, false);
                                    taskSystem->getFirstOrder()->startTime = settings->getStartWorkTime();
                                    taskSystem->getFirstOrder()->endTime = settings->getEndWorkTime();
                                    taskSystem->setTaskExpiryTimer();
                                    closeGateCDTimer = 0.0;
                                    closeGateTimerOn = false;
                                }
                            }
                            else
                            {
                                closeGateCDTimer = 0.0;
                                closeGateTimerOn = false;
                            }
                        }
                        else if (!isInsideGate && (door->getDoorState() == DOORSTATE_CLOSED))
                        {
                            //Tasker* newTask = GOAPTaskMgr_createNewTask(order->aiImplementation->taskRepertoire, OPEN_DOOR, door, currentTask->priority, currentTask->weight, door->getPosition(), settings->getStartWorkTime(), settings->getEndWorkTime());
                            //order->setCurrentGoal(newTask, order->currentGoalScore + 1.0, order->currentGoalPriority);
                            //if (body) body->setCurrentAction(newTask);
                            taskSystem->addOrder(OPEN_DOOR, door, door->pos, true, false);
                            taskSystem->getFirstOrder()->startTime = settings->getStartWorkTime();
                            taskSystem->getFirstOrder()->endTime = settings->getEndWorkTime();
                            taskSystem->setTaskExpiryTimer();
                        }
                    }
                }
            }
        }
    }
#pragma endregion
    Item* (*takeOneItemOnly_orig)(Inventory* thisptr, GameData* item);
    Item* takeOneItemOnly_hook(Inventory* thisptr, GameData* item)
    {
        
        Item* out = takeOneItemOnly_orig(thisptr, item);
        if (out && lockedEquippedItems)
        {
            if (out->isEquipped) return nullptr;
        }
        return out;
    }
    bool (*takeItem_EntireStack_orig)(Inventory* thisptr, Item* what);
    bool takeItem_EntireStack_hook(Inventory* thisptr, Item* what)
    {
        if (what && what->isEquipped) return false;
        return takeItem_EntireStack_orig(thisptr, what);
    }

    bool (*canItemGoHere_orig)(InventorySection* thisptr, Item* item, int x, int y);
    bool canItemGoHere_hook(InventorySection* thisptr, Item* item, int x, int y)
    {
        if (lockedEquippedItems && thisptr->isAnEquippedItemSection)
        {
            return false;
        }
        return canItemGoHere_orig(thisptr, item, x, y);
    }

    bool (*_NV_hasRoomForItem_orig)(InventorySection* thisptr, GameData* _itemData, int quantity);
    bool _NV_hasRoomForItem_hook(InventorySection* thisptr, GameData* _itemData, int quantity)
    {
        if (lockedEquippedItems && thisptr->isAnEquippedItemSection)
        {
            return false;
        }
        return _NV_hasRoomForItem_orig(thisptr, _itemData, quantity);
    }

    bool (*getValidInventoryPosition_orig)(InventorySection* thisptr, Item* item, int& x, int& y);
    bool getValidInventoryPosition_hook(InventorySection* thisptr, Item* item, int& x, int& y)
    {
        if (lockedEquippedItems && thisptr->isAnEquippedItemSection)
        {
            return false;
        }
        return getValidInventoryPosition_orig(thisptr, item, x, y);
    }

    bool (*_NV_addItem_orig)(InventorySection* thisptr, Item* itemToAdd, int quantity);
    bool _NV_addItem_hook(InventorySection* thisptr, Item* itemToAdd, int quantity)
    {
        if (lockedEquippedItems && thisptr->isAnEquippedItemSection)
        {
            return false;
        }
        return _NV_addItem_orig(thisptr, itemToAdd, quantity);
    }

    bool checkInventorySettings = false;

    float (*findResourceDestinationForMe_orig)(AI* thisptr, const hand& in, hand& out, bool justAsking);
    float findResourceDestinationForMe_hook(AI* thisptr, const hand& in, hand& out, bool justAsking)
    {
        Character* character = nullptr;
        SquadSettingsInfo* settings = nullptr;
        if (thisptr)
        {
            character = thisptr->getCharacter();
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(thisptr->getPlatoon());
        }
        if (settings && settings->isEnabled())
        {
            if (settings->getPutResourcesInStorage())
            {
                checkInventorySettings = true;
            }
        }
        float score = findResourceDestinationForMe_orig(thisptr, in, out, justAsking);
        checkInventorySettings = false;

        return score;
    }

    float (*findResourceDestinationForMyLoot_orig)(AI* thisptr, const hand& in, hand& out, bool justAsking);
    float findResourceDestinationForMyLoot_hook(AI* thisptr, const hand& in, hand& out, bool justAsking)
    {
        Character* character = nullptr;
        SquadSettingsInfo* settings = nullptr;
        if (thisptr)
        {
            character = thisptr->getCharacter();
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(thisptr->getPlatoon());
        }
        if (settings && settings->isEnabled())
        {
            if (settings->getPutLootsInStorage())
            {
                checkInventorySettings = true;
            }
        }
        // this calls getExcessLoot inside which then calls getAllStolenItem
        float score = findResourceDestinationForMyLoot_orig(thisptr, in, out, justAsking);
        // this only stop the game from ditching resource when all loot items are equipped
        // it'll still ditch all loots if there's one that isn't
        // need to find somewhere else that does the actual ditching items logic
        // should look into all the ones that call getAllStolenItem
        // 340d40 is called by task_fillmachine (likely this one)

        checkInventorySettings = false;

        return score;
    }

    void (*Task_FillMachine_putStolenItemsInStorage_orig)(Tasker* thisptr, Inventory* inv, Building* build);
    void Task_FillMachine_putStolenItemsInStorage_hook(Tasker* thisptr, Inventory* inv, Building* build)
    {
        Character* character = inv->getCallbackCharacter();
        Platoon* squad = nullptr;
        SquadSettingsInfo* settings = nullptr;
        if (character && character->getPlatoon()) squad = character->getPlatoon()->me;
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled() && settings->getPutLootsInStorage())
        {
            checkInventorySettings = true;
        }
        Task_FillMachine_putStolenItemsInStorage_orig(thisptr, inv, build);

        checkInventorySettings = false;
    }

    void (*getResourceItems_orig)(Inventory* thisptr, ogre_unordered_set<GameData*>::type& out, bool buildingMatsToo);
    void getResourceItems_hook(Inventory* thisptr, ogre_unordered_set<GameData*>::type& out, bool buildingMatsToo)
    {
        if (checkInventorySettings)
        {
            Character* character = thisptr->getCallbackCharacter();
            SquadSettingsInfo* settings = nullptr;
            if (character && character->getPlatoon())
            {
                settings = SquadAutonomySettings::getSingleton().getSquadSettings(character->getPlatoon()->me);
            }
            if (settings && settings->isEnabled() && settings->getPutResourcesInStorage())
            {
                bool leaveOneFood = false;
                RaceData* race = character->getRace();
                lektor<Item*> outItems = thisptr->getAllItems();
                for (int i = 0; i < outItems.size(); ++i)
                {
                    auto item = outItems[i];
                    if (!item) continue;
                    GameData* data = item->getGameData();
                    if (!data) continue;
                    if (settings->getIgnoreEquipped() && item->isEquipped) continue;
                    if (settings->hasForbidItem(item)) continue;
                    itemType type = data->type;
                    if (type == 4)
                    {
                        if (item->itemFunction == ITEM_NO_FUNCTION)
                        {
                            out.insert(data);
                        }
                        else if (item->itemFunction == ITEM_FOOD_RESTRICTED)
                        {
                            if (race && race->canEat(item, character->isAnimal()))
                            {
                                if (leaveOneFood)
                                {
                                    out.insert(data);
                                }
                                leaveOneFood = true;
                            }
                            else out.insert(data);
                        }
                        else if (item->itemFunction == ITEM_FOOD)
                        {
                            if (leaveOneFood)
                            {
                                out.insert(data);
                            }
                            leaveOneFood = true;
                        }
                    }
                    Logger::logDebug(character->displayName + " put resources in storage: " + item->displayName);
                }
                return;
            }
        }
        getResourceItems_orig(thisptr, out, buildingMatsToo);
    }

    void (*getAllStolenItems_orig)(Inventory* thisptr, lektor<Item*>& all, bool includeUnknown);
    void getAllStolenItems_hook(Inventory* thisptr, lektor<Item*>& all, bool includeUnknown)
    {
        getAllStolenItems_orig(thisptr, all, includeUnknown);
        if (checkInventorySettings)
        {
            Character* character = thisptr->getCallbackCharacter();
            SquadSettingsInfo* settings = nullptr;
            if (character && character->getPlatoon())
            {
                settings = SquadAutonomySettings::getSingleton().getSquadSettings(character->getPlatoon()->me);
            }
            if (settings && settings->isEnabled() && settings->getPutLootsInStorage())
            {
                lektor<Item*> outItems;
                for (int i = 0; i < all.size(); ++i)
                {
                    auto item = all[i];
                    if (!item) continue;
                    if (settings->getIgnoreEquipped() && item->isEquipped) continue;
                    if (settings->hasForbidItem(item)) continue;
                    lektorEx::push_back(outItems, item);
                    //Logger::logDebug(character->displayName + " put loots in storage: " + item->displayName);
                }
                all = outItems;
                for (int i = 0; i < all.size(); ++i)
                {
                    auto item = all[i];
                    Logger::logDebug(character->displayName + " put loots in storage: " + item->displayName);
                }
            }
        }
    }
    

    float (*SpeedSelector_getMoveSpeed_orig)(SpeedSelector* thisptr, Character* character, MoveSpeed speed);
    float SpeedSelector_getMoveSpeed_hook(SpeedSelector* thisptr, Character* character, MoveSpeed speed)
    {
        Platoon* squad = nullptr;
        SquadSettingsInfo* settings = nullptr;
        if (character && character->getPlatoon()) squad = character->getPlatoon()->me;
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            if (!settings->getAutoMovementSpeed()) speed = character->getMovementSpeedOrders();
        }
        return SpeedSelector_getMoveSpeed_orig(thisptr, character, speed);
    }

    bool (*Package_HangAroundBar_signalStart_orig)(AIPackage* thisptr);
    bool Package_HangAroundBar_signalStart_hook(AIPackage* thisptr)
    {
        Platoon* squad = thisptr->squad;
        SquadSettingsInfo* settings = nullptr;
        ActivePlatoon* activePlatoon = nullptr;
        if (squad)
        {
            activePlatoon = squad->activePlatoon;
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        }
        if (settings && settings->isEnabled())
        {
            if (settings->getTargetTowns().size() > 0)
            {
                Blackboard* bb = thisptr->blackboard;
                if (bb)
                {
                    if (!bb->currentTownLocation || bb->currentTownLocation != settings->getCurrentTargetTown())
                    {
                        return false;
                    }
                }
            }
        }
        return Package_HangAroundBar_signalStart_orig(thisptr);
    }


    bool (*Package_HangAroundBar_signalEnd_orig)(AIPackage* thisptr);
    bool Package_HangAroundBar_signalEnd_hook(AIPackage* thisptr)
    {
        Platoon* squad = thisptr->squad;
        SquadSettingsInfo* settings = nullptr;
        ActivePlatoon* activePlatoon = nullptr;
        if (squad)
        {
            activePlatoon = squad->activePlatoon;
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        }
        if (settings && settings->isEnabled())
        {
            if (settings->getTargetTowns().size() > 0)
            {
                Blackboard* bb = thisptr->blackboard;
                if (bb)
                {
                    if (!bb->currentTownLocation || bb->currentTownLocation != settings->getCurrentTargetTown())
                    {
                        return true;
                    }
                }
            }
        }
        return Package_HangAroundBar_signalEnd_orig(thisptr);
    }

    void (*Package_HangAroundBar_activateAndSetup_orig)(AIPackage* thisptr);
    void Package_HangAroundBar_activateAndSetup_hook(AIPackage* thisptr)
    {
        // inside calls getNearishTown and assign that to missionTown
        Platoon* squad = thisptr->squad;
        SquadSettingsInfo* settings = nullptr;
        ActivePlatoon* activePlatoon = nullptr;
        if (squad)
        {
            activePlatoon = squad->activePlatoon;
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        }
        if (settings && settings->isEnabled())
        {
            if (settings->getTargetTowns().size() > 0)
            {
                Blackboard* bb = thisptr->blackboard;
                if (bb)
                {
                    if (!bb->currentTownLocation || bb->currentTownLocation != settings->getCurrentTargetTown())
                    {
                        return;
                    }
                }
            }
        }
        Package_HangAroundBar_activateAndSetup_orig(thisptr);
    }

    void (*Package_WanderingTrader_activateAndSetup_orig)(AIPackage* thisptr);
    void Package_WanderingTrader_activateAndSetup_hook(AIPackage* thisptr)
    {
        // inside calls getNearishTown and assign that to missionTown
        Platoon* squad = thisptr->squad;
        SquadSettingsInfo* settings = nullptr;
        ActivePlatoon* activePlatoon = nullptr;
        Blackboard* bb = thisptr->blackboard;
        if (squad)
        {
            activePlatoon = squad->activePlatoon;
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        }
        if (settings && settings->isEnabled())
        {
            for (auto iter = activePlatoon->things.begin(); iter != activePlatoon->things.end(); ++iter)
            {
                auto obj = reinterpret_cast<Character*>(*iter);
                if (obj == squad->getSquadLeader()) continue;
                CharBody* body = obj->getBody();
                if (body) body->endAction();
            }

            if (settings->getTargetTowns().size() > 0)
            {
                if (bb)
                {
                    // grace period for when loading a game
                    // TODO: find better way for this
                    if (bb->getTimeSpentInTown_inGameHours() > 2.0 && bb->getCurrentTownLocation() == settings->getCurrentTargetTown())
                    {
                        settings->nextTargetTown();
                    }
                }
            }
        }

        Package_WanderingTrader_activateAndSetup_orig(thisptr);

        if (settings && settings->isEnabled())
        {
            // overwrite mission town here
            if (settings->getTargetTowns().size() > 0)
            {
                thisptr->missionTown = settings->getCurrentTargetTown();
                //TownBase* targetTown = reinterpret_cast<TownBase*>(reinterpret_cast<uintptr_t>(thisptr) + 0xb0);
                //targetTown = settings->getCurrentTargetTown();
            }
            else if (thisptr->missionTown.getTown())
            {
                TownType type = thisptr->missionTown.getTown()->townType;
                switch (type)
                {
                case TownType::TOWN_NULL:
                case TownType::TOWN_POI:
                case TownType::TOWN_RUINS:
                case TownType::TOWN_PRISON:
                case TownType::TOWN_NEST:
                case TownType::TOWN_NEST_MARKER:
                    thisptr->missionTown = shou->townList->getNearishTown(squad->getFaction(), squad->pos, nullptr, bb->getCurrentTownLocation(), true, TOWN_TOWN | TOWN_VILLAGE | TOWN_MILITARY | TOWN_OUTPOST | TOWN_SLAVE_CAMP);
                default:
                    break;
                }
            }
        }
    }

    // preventing the package with wanderingTrader blackboard signal from starting until all members are ready
    bool (*Package_WanderingTrader_signalStart_orig)(AIPackage* thisptr);
    bool Package_WanderingTrader_signalStart_hook(AIPackage* thisptr)
    {
        
        Platoon* squad = thisptr->squad;
        SquadSettingsInfo* settings = nullptr;
        ActivePlatoon* activePlatoon = nullptr;
        if (squad)
        {
            activePlatoon = squad->activePlatoon;
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        }
        if (settings && settings->isEnabled())
        {
            //check if all squads members are awake/active
            for (auto iter = activePlatoon->things.begin(); iter != activePlatoon->things.end(); ++iter)
            {
                auto obj = reinterpret_cast<Character*>(*iter);
                StateBroadcastData* stateBroadcast = obj->getStateBroadcast();
                if (stateBroadcast)
                {
                    if (stateBroadcast->isSleeping || stateBroadcast->unconcious)
                    {
                        return false;
                    }
                }
            }

        }
        
        return Package_WanderingTrader_signalStart_orig(thisptr);
    }

    bool (*Package_WanderingTrader_signalEnd_orig)(AIPackage* thisptr);
    bool Package_WanderingTrader_signalEnd_hook(AIPackage* thisptr)
    {
        Platoon* squad = thisptr->squad;
        SquadSettingsInfo* settings = nullptr;
        ActivePlatoon* activePlatoon = nullptr;
        if (squad)
        {
            activePlatoon = squad->activePlatoon;
            settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        }
        if (settings && settings->isEnabled())
        {
            for (auto iter = activePlatoon->things.begin(); iter != activePlatoon->things.end(); ++iter)
            {
                auto obj = reinterpret_cast<Character*>(*iter);
                StateBroadcastData* stateBroadcast = obj->getStateBroadcast();
                if (stateBroadcast)
                {
                    if (stateBroadcast->isSleeping)
                    {
                        return true;
                    }
                }
            }
        }
        bool result = Package_WanderingTrader_signalEnd_orig(thisptr);
        
        if (result)
        {
            if (settings && settings->isEnabled())
            {
                Blackboard* bb = thisptr->blackboard;
                TownBase* currentTown = bb ? bb->getCurrentTownLocation() : nullptr;
                if (!currentTown) return false;
                TownType townType = currentTown->townType;
                switch (townType)
                {
                case TownType::TOWN_NULL:
                case TownType::TOWN_POI:
                case TownType::TOWN_RUINS:
                case TownType::TOWN_PRISON:
                case TownType::TOWN_NEST:
                case TownType::TOWN_NEST_MARKER:
                    return false;
                default:
                    break;
                }
                if (settings->getTargetTowns().size() > 0)
                {
                    if (bb)
                    {
                        if (!settings->getStopAtTownsAlongTheWay())
                        {
                            if (currentTown != settings->getCurrentTargetTown()) return false;
                        }
                    }
                }
            }
        }
        
        return result;
    }


    // task scoring
    // I mostly use this to prevent unwanted actions (working during rest hours or resting during work hours)
    float (*score_orig)(Tasker* thisptr, AI* ai);
    float score_hook(Tasker* thisptr, AI* ai)
    {
        Platoon* squad = nullptr;
        SquadSettingsInfo* settings = nullptr;
        StateBroadcastData* stateBroadcast = nullptr;
        Character* character = nullptr;
        AITaskSytem* taskSystem = nullptr;
        if (ai)
        {
            squad = ai->getPlatoon();
            character = ai->getCharacter();
            stateBroadcast = ai->getStateBroadcast();
            taskSystem = ai->getTaskSystem();
        }
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled() && thisptr)
        {
            TaskType type = thisptr->key();
            const TaskData* taskData = thisptr->getTaskData();
            if (taskData && taskData->isPermaJob()) return score_orig(thisptr, ai);
            if (taskSystem && taskSystem->hasOrders()) return 0.0;

            if (gui->selectedPlayerCharacter && gui->selectedPlayerCharacter == character)
            {
                Tasker* currentGoal = taskSystem->tryToGetCurrentGoal();
                if (currentGoal) Logger::logDebug(character->displayName + " Current Goal: " + sc::toString(static_cast<int>(currentGoal->key())), Logger::AI_SCORING, true);
                Logger::logDebug(character->displayName + " score TaskType: " + sc::toString(static_cast<int>(type)), Logger::AI_SCORING, true);
            }

            if (type == MAN_A_TURRET || type == MAN_A_TURRET_ON_BUILDING)
            {
                if (!settings->getManTurrets() || settings->isRestTime())
                {
                    return 0.0;
                }
            }
            else if (type == BODYGUARD || type == FOLLOW_SQUADLEADER)
            {
                Character* leader = squad->getSquadLeader();
                StateBroadcastData* leaderState = nullptr;
                OrdersReceiver* leaderOrder = nullptr;
                if (!character->isAnimal())
                {
                    if (leader)
                    {
                        if (settings->isRestTime() && leader->amInsideTownWalls() && character->amInsideTownWalls())
                        {
                            return 0.0;
                        }
                        leaderState = leader->getStateBroadcast();
                        leaderOrder = leader->getOrdersReciever();
                    }
                    if (leaderState && (leaderState->isSleeping || leaderState->isSitting))
                    {
                        return 0.0;
                    }
                }
            }
            else if (type == MAN_THE_GATE || type == STAND_AT_GUARD_NODE_HOMEBUILDING_INDOORS_ONLY || type == STAND_AT_GUARD_NODE_HOMEBUILDING_IN_OUT || type == STAND_AT_GUARD_NODE_HOMETOWN_OUTSIDE ||
                type == TERRITORIAL_AGGRESSION_BUT_DONT_LEAVE_HOME || type == ATTACK_ENEMIES ||
                type == AUTO_LABOURING_MINES || type == AUTO_LABOURING_MINES_PRETEND)
            {
                if (type == TERRITORIAL_AGGRESSION_BUT_DONT_LEAVE_HOME || type == ATTACK_ENEMIES)
                {
                    if (!settings->getAttackEnemies())
                    {
                        return 0.0;
                    }
                    if (settings->getIgnoreEnemiesInNonHostile())
                    {
                        Blackboard* bb = squad->getBlackboard();
                        TownBase* currentTown = bb ? bb->getCurrentTownLocation() : nullptr;
                        Faction* townFaction = currentTown ? currentTown->getFaction() : nullptr;
                        if (townFaction && townFaction->relations && !townFaction->relations->isEnemy(squad->getFaction()))
                        {
                            return 0.0;
                        }
                    }
                }
                if (settings->isRestTime())
                {
                    return 0.0;
                }
            }
            else if (type == PROTECT_ALLIES || type == PROTECT_ALLIES_STAY_IN_TOWN || type == PROTECT_OWN_SQUAD)
            {
                if (!settings->getProtectAllies())
                {
                    return 0.0;
                }
                if (stateBroadcast && stateBroadcast->isSleeping && !character->isLiterallyUnderMeleeAttackRightNowForSure())
                {
                    return 0.0;
                }
            }
            else if (type == JOB_MEDIC || type == JOB_REPAIR_ROBOT)
            {
                if (!settings->getDoMedic())
                {
                    return 0.0;
                }
                if (stateBroadcast && stateBroadcast->isSleeping)
                {
                    MedicalSystem* medical = character->getMedical();
                    if (medical && !medical->isFullyRested())
                    {
                        return 0.0;
                    }
                }
            }
            else if (type == PATROL)
            {
                if (settings->isRestTime())
                {
                    return 0.0;
                }
            }
            else if (type == RELAX_IN_TOWN_PACKAGE)
            {
                if (settings->hasTask(SHOPPING) && settings->getDoShopping())
                {
                    hand dummy;
                    ai->findShop(nullptr, dummy, true);
                    if (dummy)
                    {
                        if (character) Logger::logDebug(character->displayName + " can't relax, found shop.", SHOPPING);
                        return 0.0;
                    }
                }
            }
            else if (type == FIND_AND_RESCUE || type == FIND_AND_RESCUE_IF_THERES_BEDS || type == FIND_AND_RESCUE_LEADER)
            {
                if (!settings->getDoRescue())
                {
                    return 0.0;
                }
            }
            else if (type == SHOPPING)
            {
                if (!settings->getDoShopping()) return 0.0;
                Blackboard* bb = squad->getBlackboard();
                if (bb->howManyGuysDoingThisGoal(thisptr, character) > 0)
                {
                    return 0.0;
                }
            }
            else if (type == LOOT_THE_DEAD)
            {
                if (!settings->getDoLooting())
                {
                    return 0.0;
                }
            }
            else if (type == PUT_LOOT_IN_STORAGE)
            {
                if (!settings->getPutLootsInStorage())
                {
                    return 0.0;
                }
            }
            else if (type == DITCH_ALL_RESOURCES)
            {
                if (!settings->getPutResourcesInStorage())
                {
                    return 0.0;
                }
            }
        }

        float score = score_orig(thisptr, ai);


        if (settings && settings->isEnabled() && thisptr)
        {
            TaskType type = thisptr->key();
            //const TaskData* taskData = thisptr->getTaskData();
            //if (taskData && taskData->isPermaJob() && type != SIT_AROUND) return score;
            if (type == AQUIRE_FOOD_AT_HOMEBASE || type == GRAB_ONE_FOOD)
            {
                // AQUIRE_FOOD_AT_HOMEBASE scoring use scoreFindFoodOnGround and 
                // should returns 1.0 if medicalSystem->hunger is < 2.4 and 0.1 if < 1.2
                // x10 it becomes 10.0 and 1.0
                score * 10.0;
            }
            else if (type == LOOT_THE_DEAD)
            {
                score * 2.0;
            }
            else if (type == RELAX_IN_TOWN_PACKAGE)
            {
                Character* leader = squad->getSquadLeader();
                if (leader && character != leader)
                {
                    OrdersReceiver* leaderOrder = leader->getOrdersReciever();
                    if (leaderOrder)
                    {
                        const TaskMatch currentGoal = leaderOrder->getCurrentGoal();
                        if (currentGoal.key() == RELAX_IN_TOWN_PACKAGE)
                        {
                            score * 2.0;
                        }
                    }
                }
            }
            else if (type == STAY_IN_HOME || type == SIT_AROUND)
            {
                if (!settings->isRestTime())
                {
                    score * 0.0001;
                }
            }
            if (gui->selectedPlayerCharacter && gui->selectedPlayerCharacter == character)
            {
                Logger::logDebug(character->displayName + " score TaskType: " + sc::toString(static_cast<int>(type)) + " - " + sc::toString(score), Logger::AI_SCORING, true);
            }
        }

        return score;
    }

    float (*_NV_scoreGoToBed_orig)(AI* thisptr, const hand& subject, const Ogre::Vector3& _a2);
    float _NV_scoreGoToBed_hook(AI* thisptr, const hand& subject, const Ogre::Vector3& _a2)
    {
        //float score = _NV_scoreGoToBed_orig(thisptr, subject, _a2);
        Platoon* squad = nullptr;
        SquadSettingsInfo* settings = nullptr;
        StateBroadcastData* stateBroadcast = nullptr;
        Character* character = nullptr;
        AITaskSytem* taskSystem = nullptr;
        if (thisptr)
        {
            squad = thisptr->getPlatoon();
            taskSystem = thisptr->getTaskSystem();
            character = thisptr->getCharacter();
            stateBroadcast = thisptr->getStateBroadcast();
        }
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            //Logger::log("score-gotobed", Logger::Info, true);
            MedicalSystem* medical = nullptr;
            RaceData* race = nullptr;
            Faction* faction = nullptr;
            if (character)
            {
                race = character->getRace();
                medical = character->getMedical();
                faction = character->getFaction();
            }
            //for auto sleep task
            if (faction && faction->isPlayer)
            {
                //DebugLog(character->displayName + "AutoSleep");
                return _NV_scoreGoToBed_orig(thisptr, subject, _a2);
            }

            if (settings->getRestUntilHealed())
            {

                if (race && !race->robot && medical && medical->restedState < settings->getHealedThresholdP() && medical->scoreFirstAidNeed(false) < 0.1)
                {
                    if (stateBroadcast && stateBroadcast->isSleeping)
                    {
                        //DebugLog("GoToBed continue sleep until healed");
                        //DebugLog(character->displayName + " medical restedstate: " + sc::toString(medical->restedState));
                        return 5.0;
                    }
                    if (settings->isRestTime())
                    {
                        //DebugLog("GoToBed rest");
                        return 5.0;
                    }
                    if (medical->restedState <= settings->getRestThresholdP()) return 20.0;
                }
            }
            if (settings->getDoSleep())
            {
                if (settings->isRestTime())
                {
                    if (stateBroadcast && !stateBroadcast->isSleeping)
                    {
                        //DebugLog(character->displayName + "GoToBed normal");
                        float minuteSinceLastSlept = stateBroadcast->lastSlept.getHoursPassed() * 60.0;
                        if (minuteSinceLastSlept < 120.0)
                        {
                            return 0.0;
                        }
                        if (minuteSinceLastSlept < 480.0)
                        {
                            return 0.01;
                        }
                        if (minuteSinceLastSlept < 720.0)
                        {
                            return 0.1;
                        }
                        if (minuteSinceLastSlept < 1080.0)
                        {
                            return 0.5;
                        }
                        return 1.0;
                    }
                }
            }
            return 0.0;
            //Logger::log("end gotobed", Logger::Info, true);
        }
        return _NV_scoreGoToBed_orig(thisptr, subject, _a2);
    }

    float (*_NV_scoreGetOutOfBed_orig)(AI* thisptr, const hand& subject, const Ogre::Vector3& _a2);
    float _NV_scoreGetOutOfBed_hook(AI* thisptr, const hand& subject, const Ogre::Vector3& _a2)
    {
        //float score = _NV_scoreGetOutOfBed_orig(thisptr, subject, _a2);
        Platoon* squad = nullptr;
        SquadSettingsInfo* settings = nullptr;
        StateBroadcastData* stateBroadcast = nullptr;
        Character* character = nullptr;
        AITaskSytem* taskSystem = nullptr;
        if (thisptr)
        {
            squad = thisptr->getPlatoon();
            taskSystem = thisptr->getTaskSystem();
        }

        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled() && thisptr)
        {
            //Logger::log("score-getoutofbed", Logger::Info, true);
            character = thisptr->getCharacter();
            MedicalSystem* medical = nullptr;
            RaceData* race = nullptr;
            Faction* faction = nullptr;
            if (character)
            {
                race = character->getRace();
                medical = character->getMedical();
                faction = character->getFaction();
                stateBroadcast = character->getStateBroadcast();
            }
            Tasker* currentGoal = taskSystem->tryToGetCurrentGoal();
            if (currentGoal && (currentGoal->key() == GO_HOME_AND_GO_TO_BED || currentGoal->key() == GO_HOME_AND_GO_TO_BED_SECURE))
            {
                //if still injured and has get rest until healed
                if (character->isLiterallyUnderMeleeAttackRightNowForSure())
                {
                    //DebugLog("GetOutOfBed under melee attack");
                    return 1.0;
                }
                if (settings->getRestUntilHealed() && race && !race->robot && medical && medical->restedState < settings->getHealedThresholdP() && medical->scoreFirstAidNeed(false) < 0.1)
                {
                    //DebugLog(character->displayName + " medical restedstate: " + sc::toString(medical->restedState));
                    //DebugLog("GetOutOfBed rest until healed");
                    return 0.0;
                }
                if (settings->getDoSleep())
                {
                    if (!settings->isRestTime())
                    {
                        //DebugLog("GetOutOfBed Sleep outside of rest time");
                        return 1.0;
                    }
                }
            }
            //Logger::log("End score-getoutofbed", Logger::Info, true);
        }
        return _NV_scoreGetOutOfBed_orig(thisptr, subject, _a2);
    }

    //
    // hooks for functions that need isPlayer to be true to work
    //
    bool (*wantsToEatNow_orig)(Character* thisptr);
    bool wantsToEatNow_hook(Character* thisptr)
    {
        //this calls Character::amSomeoneWhoNeedsToEatToLive() which checks if the faction->isPlayer is true so we have to return PI for proper logic
        Platoon* squad = nullptr;
        SquadSettingsInfo* settings = nullptr;
        Faction* faction = thisptr->getFaction();
        bool removePI = false;
        if (thisptr && thisptr->getPlatoon()) squad = thisptr->getPlatoon()->me;
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            if (faction && !faction->isPlayer)
            {
                faction->isPlayer = settings->getPlayerInterface();
                removePI = true;
            }
        }
        bool result = wantsToEatNow_orig(thisptr);
        if (settings && settings->isEnabled() && faction && removePI)
        {
            faction->isPlayer = nullptr;
        }
        return result;
    }

    int (*_NV_getMoney_orig)(Character* thisptr);
    int _NV_getMoney_hook(Character* thisptr)
    {
        Platoon* squad = nullptr;
        SquadSettingsInfo* settings = nullptr;
        Faction* faction = thisptr->getFaction();
        bool removePI = false;
        if (thisptr && thisptr->getPlatoon()) squad = thisptr->getPlatoon()->me;
        if (squad) settings = SquadAutonomySettings::getSingleton().getSquadSettings(squad);
        if (settings && settings->isEnabled())
        {
            if (faction && !faction->isPlayer)
            {
                faction->isPlayer = settings->getPlayerInterface();
                removePI = true;
            }
        }
        int money = _NV_getMoney_orig(thisptr);
        if (settings && settings->isEnabled() && faction && removePI)
        {
            faction->isPlayer = nullptr;
        }
        return money;
    }

    // GOAPTaskMgr::setupGOAP is called in the orig so we can get our original TaskData duration here
    bool (*initialisation_orig)(GameWorld* thisptr);
    bool initialisation_hook(GameWorld* thisptr)
    {
        bool result = initialisation_orig(thisptr);
        if (result)
        {
            Logger::log("Initialised gameworld data", Logger::Info, false);
            auto relaxData = getTaskDataConst(RELAX_IN_TOWN_PACKAGE);
            OriginalTaskDataDuration* relaxOrig = new OriginalTaskDataDuration(relaxData->durationMin, relaxData->durationFuzz, relaxData->isDurationBased, relaxData->endsAfterTime);
            taskTypeOrigDataDuration[RELAX_IN_TOWN_PACKAGE] = relaxOrig;
            /*DebugLog("relax Task : " + sc::toString(relaxData->durationMin) + ", " + sc::toString(relaxData->durationFuzz)
                + ", " + sc::toString(relaxData->isDurationBased) + ", " + sc::toString(relaxData->endsAfterTime));*/
            auto goHomeToBedData = getTaskDataConst(GO_HOME_AND_GO_TO_BED);
            OriginalTaskDataDuration* goHomeToBedOrig = new OriginalTaskDataDuration(goHomeToBedData->durationMin, goHomeToBedData->durationFuzz, goHomeToBedData->isDurationBased, goHomeToBedData->endsAfterTime);
            taskTypeOrigDataDuration[GO_HOME_AND_GO_TO_BED] = goHomeToBedOrig;
            /*DebugLog("go bed Task : " + sc::toString(goHomeToBedData->durationMin) + ", " + sc::toString(goHomeToBedData->durationFuzz)
                + ", " + sc::toString(goHomeToBedData->isDurationBased) + ", " + sc::toString(goHomeToBedData->endsAfterTime));*/
            auto patrolTownData = getTaskDataConst(PATROL_TOWN);
            OriginalTaskDataDuration* patrolTownOrig = new OriginalTaskDataDuration(patrolTownData->durationMin, patrolTownData->durationFuzz, patrolTownData->isDurationBased, patrolTownData->endsAfterTime);
            taskTypeOrigDataDuration[PATROL_TOWN] = patrolTownOrig;
        }
        return result;
    }

    // for preventing crash when using with NeedSleep (and any mod that call this in the main menu)
    bool (*getVisible_orig)(DialogueWindow* thisptr);
    bool getVisible_hook(DialogueWindow* thisptr)
    {
        if (!thisptr) return false;
        return getVisible_orig(thisptr);
    }

    void init(unsigned int platform, const std::string& version, uintptr_t baseAddr)
    {
        modPath = GetCurrentDLLDirectory();

        if (version == "1.0.65")
        {
            if (platform == 1) //Steam
            {
                *(uintptr_t*)&SquadAutonomy::EscMenu_openedOtherWindows = baseAddr + 0x916250;
                *(uintptr_t*)&SquadAutonomy::rentedBeds = baseAddr + 0x212db18;
                *(uintptr_t*)&SquadAutonomy::Package_HangAroundBar_signalStart = baseAddr + 0x291eb0;
                *(uintptr_t*)&SquadAutonomy::Package_HangAroundBar_signalEnd = baseAddr + 0x2917d0;
                *(uintptr_t*)&SquadAutonomy::Package_HangAroundBar_activateAndSetup = baseAddr + 0x293290;
                *(uintptr_t*)&SquadAutonomy::Package_WanderingTrader_signalStart = baseAddr + 0x286960;
                *(uintptr_t*)&SquadAutonomy::Package_WanderingTrader_signalEnd = baseAddr + 0x286a10;
                *(uintptr_t*)&SquadAutonomy::Package_WanderingTrader_activateAndSetup = baseAddr + 0x286700;
                //*(uintptr_t*)&SquadAutonomy::Package_WanderingTrader_clearMissionTown = baseAddr + 0x288b90;
                *(uintptr_t*)&SquadAutonomy::_MainColorCode = baseAddr + 0x01f48238;
                *(uintptr_t*)&SquadAutonomy::_GreyedColorCode = baseAddr + 0x01f48350;
                *(uintptr_t*)&SquadAutonomy::taskTypetaskData = baseAddr + 0x1ce80f0;
                *(uintptr_t*)&SquadAutonomy::getTaskDataConst = baseAddr + 0x283F40;
                //*(uintptr_t*)&SquadAutonomy::CharBody_NV_setCurrentAction = baseAddr + 0x5C6430;
                //*(uintptr_t*)&SquadAutonomy::CharMovement_NV_setDestination = baseAddr + 0x6607E0;
                *(uintptr_t*)&SquadAutonomy::Task_ManTheGate_Update = baseAddr + 0x342bf0;
                *(uintptr_t*)&SquadAutonomy::Task_ManTheGate_FindGate = baseAddr + 0x338650;
                *(uintptr_t*)&SquadAutonomy::Task_MoveToDoor_Gate_ChooseSide_gatePosition = baseAddr + 0x332ef0;
                *(uintptr_t*)&SquadAutonomy::Task_OpenDoor_StartAction = baseAddr + 0x336fc0;
                *(uintptr_t*)&SquadAutonomy::Task_OpenDoor_Update = baseAddr + 0x3370b0;
                *(uintptr_t*)&SquadAutonomy::Task_FillMachine_putStolenItemsInStorage = baseAddr + 0x340d40;

                *(uintptr_t*)&SquadAutonomy::GOAPTaskMgr_createNewTask = baseAddr + 0x32eb90;
                *(uintptr_t*)&SquadAutonomy::SpeedSelector_getMoveSpeed = baseAddr + 0x3429d0;
                *(uintptr_t*)&SquadAutonomy::MessageBoxManager_createMessageBox = baseAddr + 0x6E6A90;
                //*(uintptr_t*)&SquadAutonomy::Task_Shopping_StartAction = baseAddr + 0x33a480;
                //*(uintptr_t*)&SquadAutonomy::Task_Shopping_Update = baseAddr + 0x337cc0;
                //*(uintptr_t*)&SquadAutonomy::BuildingFinderClass_getNearest = baseAddr + 0x9fa0b0;
                //*(uintptr_t*)&SquadAutonomy::buildingFinderBuildings = baseAddr + 0x2037e58;
                //*(uintptr_t*)&SquadAutonomy::buildingFinderBuildingsCount = baseAddr + 0x2037e50;
                //*(uintptr_t*)&SquadAutonomy::getTaskData = baseAddr + 0x519c10; //TaskRepertoire
                //*(uintptr_t*)&TaskPathfinder_Node_solve = baseAddr + 0x50ED70;
                //*(uintptr_t*)&TaskRepertoire_hasTask = baseAddr + 0x32dbb0;
                //*(uintptr_t*)&load = baseAddr + 0x47AC10;
            }
            else if (platform == 0) //GOG
            {
                *(uintptr_t*)&SquadAutonomy::EscMenu_openedOtherWindows = baseAddr + 0x915970;
                *(uintptr_t*)&SquadAutonomy::rentedBeds = baseAddr + 0x212BA58;
                *(uintptr_t*)&SquadAutonomy::Package_HangAroundBar_signalStart = baseAddr + 0x291a40;
                *(uintptr_t*)&SquadAutonomy::Package_HangAroundBar_signalEnd = baseAddr + 0x291360;
                *(uintptr_t*)&SquadAutonomy::Package_HangAroundBar_activateAndSetup = baseAddr + 0x292e20;
                *(uintptr_t*)&SquadAutonomy::Package_WanderingTrader_signalStart = baseAddr + 0x2864F0;
                *(uintptr_t*)&SquadAutonomy::Package_WanderingTrader_signalEnd = baseAddr + 0x2865a0;
                *(uintptr_t*)&SquadAutonomy::Package_WanderingTrader_activateAndSetup = baseAddr + 0x286290;
                //*(uintptr_t*)&SquadAutonomy::Package_WanderingTrader_clearMissionTown = baseAddr + 0x288720;
                *(uintptr_t*)&SquadAutonomy::_MainColorCode = baseAddr + 0x01f46248;
                *(uintptr_t*)&SquadAutonomy::_GreyedColorCode = baseAddr + 0x01f46360;
                *(uintptr_t*)&SquadAutonomy::taskTypetaskData = baseAddr + 0x1ce60F0;
                *(uintptr_t*)&SquadAutonomy::getTaskDataConst = baseAddr + 0x283AD0;
                //*(uintptr_t*)&SquadAutonomy::CharBody_NV_setCurrentAction = baseAddr + 0x5C6740;
                //*(uintptr_t*)&SquadAutonomy::CharMovement_NV_setDestination = baseAddr + 0x660AF0;
                *(uintptr_t*)&SquadAutonomy::Task_ManTheGate_Update = baseAddr + 0x3427a0;
                *(uintptr_t*)&SquadAutonomy::Task_ManTheGate_FindGate = baseAddr + 0x3381e0;
                *(uintptr_t*)&SquadAutonomy::Task_MoveToDoor_Gate_ChooseSide_gatePosition = baseAddr + 0x332a80;
                *(uintptr_t*)&SquadAutonomy::Task_OpenDoor_StartAction = baseAddr + 0x336b50;
                *(uintptr_t*)&SquadAutonomy::Task_OpenDoor_Update = baseAddr + 0x336c40;
                *(uintptr_t*)&SquadAutonomy::Task_FillMachine_putStolenItemsInStorage = baseAddr + 0x3408f0;

                *(uintptr_t*)&SquadAutonomy::GOAPTaskMgr_createNewTask = baseAddr + 0x32E720;
                *(uintptr_t*)&SquadAutonomy::SpeedSelector_getMoveSpeed = baseAddr + 0x342580;
                *(uintptr_t*)&SquadAutonomy::MessageBoxManager_createMessageBox = baseAddr + 0x6E63A0;
                //*(uintptr_t*)&SquadAutonomy::getTaskData = baseAddr + 0x519F20;
                //*(uintptr_t*)&load = baseAddr + 0x47AD00;
                //*(uintptr_t*)&TaskPathfinder_Node_solve = baseAddr + 0x50F080;
                //*(uintptr_t*)&TaskRepertoire_hasTask = baseAddr + 0x32D740;

            }
        }

        Localization::init(platform, version, baseAddr);
        ModSettings::getSingleton().loadFromFile();
        SquadAutonomySettings::getSingleton(); 
    }

    void hook()
    {
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&ForgottenGUI::changeFontSize), &SquadAutonomy::ForgottenGUI_changeFontSize_hook, &SquadAutonomy::ForgottenGUI_changeFontSize_orig))
            ErrorLog("Could not add ForgottenGUI::changeFontSize hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&MainBarGUI::_NV_update), &SquadAutonomy::_NV_update_hook, &SquadAutonomy::_NV_update_orig))
            ErrorLog("Could not add MainBarGUI::_NV_update hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&MainBarGUI::_CONSTRUCTOR), &SquadAutonomy::MainbarGUICONSTRUCTOR_hook, &SquadAutonomy::MainbarGUICONSTRUCTOR_orig))
            ErrorLog("Could not add &MainBarGUI::_CONSTRUCTOR hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&MainBarGUI::_DESTRUCTOR), &SquadAutonomy::MainbarGUIDESTRUCTOR_hook, &SquadAutonomy::MainbarGUIDESTRUCTOR_orig))
            ErrorLog("Could not add &MainBarGUI::_DESTRUCTOR hook!");
        
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&MainBarGUI::_NV_autoChangeSelectedObject), &SquadAutonomy::_NV_autoChangeSelectedObject_hook, &SquadAutonomy::_NV_autoChangeSelectedObject_orig))
            ErrorLog("Could not add MainBarGUI::_NV_autoChangeSelectedObject hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&MainBarGUI::tabPlatoonChange), &SquadAutonomy::tabPlatoonChange_hook, &SquadAutonomy::tabPlatoonChange_orig))
            ErrorLog("Could not add MainBarGUI::tabPlatoonChange hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&PlayerInterface::cycleSquad), &SquadAutonomy::cycleSquad_hook, &SquadAutonomy::cycleSquad_orig))
            ErrorLog("Could not add PlayerInterface::cycleSquad hook!");
        
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&DialogueWindow::getVisible), &SquadAutonomy::getVisible_hook, &SquadAutonomy::getVisible_orig))
            ErrorLog("Could not add DialogueWindow::getVisible hook!");

        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&OptionsWindow::create), &SquadAutonomy::OptionsWindow_create_hook, &SquadAutonomy::OptionsWindow_create_orig))
            ErrorLog("Could not add OptionsWindow::create hook!");
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&OptionsWindow::saveOptions), &SquadAutonomy::saveOptions_hook, &SquadAutonomy::saveOptions_orig))
            ErrorLog("Could not add OptionsWindow::saveOptions constructor hook!");*/
            /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&OptionsWindow::closeButton), &SquadAutonomy::closeButton_hook, &SquadAutonomy::closeButton_orig))
                ErrorLog("Could not add OptionsWindow::closeButton constructor hook!");*/
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&GameWorld::initialisation), &SquadAutonomy::initialisation_hook, &SquadAutonomy::initialisation_orig))
            ErrorLog("Could not add GameWorld::initialisation hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&Character::_NV_threadedUpdate), &SquadAutonomy::_NV_threadedUpdate_hook, &SquadAutonomy::_NV_threadedUpdate_orig))
            ErrorLog("Could not add Character::_NV_threadedUpdate hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&Character::wantsToEatNow), &SquadAutonomy::wantsToEatNow_hook, &SquadAutonomy::wantsToEatNow_orig))
            ErrorLog("Could not add Character::wantsToEatNow hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&Character::_NV_getMoney), &SquadAutonomy::_NV_getMoney_hook, &SquadAutonomy::_NV_getMoney_orig))
            ErrorLog("Could not add Character::_NV_getMoney hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(static_cast<void (CharMovement::*)(const Ogre::Vector3&, UpdatePriority, bool)>(&CharMovement::_NV_setDestination)),
            &SquadAutonomy::_NV_setDestination_hook, &SquadAutonomy::_NV_setDestination_orig))
            ErrorLog("Could not add Character::wantsToEatNow hook!");
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::CharMovement_NV_setDestination, &SquadAutonomy::_NV_setDestination_hook, &SquadAutonomy::_NV_setDestination_orig))
            ErrorLog("Could not add CharMovement::_NV_setDestination hook!");*/

        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&Inventory::takeOneItemOnly), &SquadAutonomy::takeOneItemOnly_hook, &SquadAutonomy::takeOneItemOnly_orig))
            ErrorLog("Could not add Inventory::takeOneItemOnly hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(static_cast<bool (Inventory::*)(Item*)>(&Inventory::takeItem_EntireStack)), &SquadAutonomy::takeItem_EntireStack_hook, &SquadAutonomy::takeItem_EntireStack_orig))
            ErrorLog("Could not add Inventory::takeItem_EntireStack hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&InventorySection::canItemGoHere), &SquadAutonomy::canItemGoHere_hook, &SquadAutonomy::canItemGoHere_orig))
            ErrorLog("Could not add InventorySection::canItemGoHere hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&InventorySection::_NV_hasRoomForItem), &SquadAutonomy::_NV_hasRoomForItem_hook, &SquadAutonomy::_NV_hasRoomForItem_orig))
            ErrorLog("Could not add InventorySection::_NV_hasRoomForItem hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&InventorySection::getValidInventoryPosition), &SquadAutonomy::getValidInventoryPosition_hook, &SquadAutonomy::getValidInventoryPosition_orig))
            ErrorLog("Could not add InventorySection::getValidInventoryPosition hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&InventorySection::_NV_addItem), &SquadAutonomy::_NV_addItem_hook, &SquadAutonomy::_NV_addItem_orig))
            ErrorLog("Could not add InventorySection::_NV_addItem hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&Inventory::getResourceItems), &SquadAutonomy::getResourceItems_hook, &SquadAutonomy::getResourceItems_orig))
            ErrorLog("Could not add Inventory::getResourceItems hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&Inventory::getAllStolenItems), &SquadAutonomy::getAllStolenItems_hook, &SquadAutonomy::getAllStolenItems_orig))
            ErrorLog("Could not add Inventory::getAllStolenItems hook!");

        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&Inventory::getAllItemsOfType), &SquadAutonomy::getAllItemsOfType_hook, &SquadAutonomy::getAllItemsOfType_orig))
            ErrorLog("Could not add Inventory::getAllItemsOfType constructor hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&Inventory::hasItemType), &SquadAutonomy::hasItemType_hook, &SquadAutonomy::hasItemType_orig))
            ErrorLog("Could not add Inventory::getAllItemsOfType constructor hook!");*/

        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&SaveManager::saveGame), &SquadAutonomy::saveGame_hook, &SquadAutonomy::saveGame_orig))
            ErrorLog("Could not add SaveManager::saveGame hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&SaveManager::loadGame), &SquadAutonomy::loadGame_hook, &SquadAutonomy::loadGame_orig))
            ErrorLog("Could not add SaveManager::loadGame hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&SaveManager::execute), &SquadAutonomy::execute_hook, &SquadAutonomy::execute_orig))
            ErrorLog("Could not add SaveManager::execute hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&SquadManagementScreen::SquadCellView::update), &SquadAutonomy::SquadCellView_update_hook, &SquadAutonomy::SquadCellView_update_orig))
            ErrorLog("Could not add SquadManagementScreen::SquadCellView::update hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&SquadManagementScreen::removeSquad), &SquadAutonomy::removeSquad_hook, &SquadAutonomy::removeSquad_orig))
            ErrorLog("Could not add SquadManagementScreen::removeSquad hook!");

        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&Ownerships::setHomeBuilding), &SquadAutonomy::setHomeBuilding_hook, &SquadAutonomy::setHomeBuilding_orig))
            ErrorLog("Could not add Tasker::score hook!");*/
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&UseableStuff::_NV_couldIOperate), &SquadAutonomy::_NV_couldIOperate_hook, &SquadAutonomy::_NV_couldIOperate_orig))
            ErrorLog("Could not add UseableStuff::_NV_couldIOperate hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&Tasker::score), &SquadAutonomy::score_hook, &SquadAutonomy::score_orig))
            ErrorLog("Could not add Tasker::score hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&TaskData::_isRequirementsComplete), &SquadAutonomy::_isRequirementsComplete_hook, &SquadAutonomy::_isRequirementsComplete_orig))
            ErrorLog("Could not add TaskData::_isRequirementsComplete hook!");
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&TaskData::runTargetFind), &SquadAutonomy::runTargetFind_hook, &SquadAutonomy::runTargetFind_orig))
            ErrorLog("Could not add runTargetFind hook!");*/
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&Ownerships::setHomeTown), &SquadAutonomy::setHomeTown_hook, &SquadAutonomy::setHomeTown_orig))
            ErrorLog("Could not add AI::setHomeTown hook!");*/
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AI::_NV_scoreGetOutOfBed), &SquadAutonomy::_NV_scoreGetOutOfBed_hook, &SquadAutonomy::_NV_scoreGetOutOfBed_orig))
            ErrorLog("Could not add AI::_NV_scoreGetOutOfBed hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AI::_NV_scoreGoToBed), &SquadAutonomy::_NV_scoreGoToBed_hook, &SquadAutonomy::_NV_scoreGoToBed_orig))
            ErrorLog("Could not add AI::_NV_scoreGoToBed hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AI::findMineToWorkAt), &SquadAutonomy::findMineToWorkAt_hook, &SquadAutonomy::findMineToWorkAt_orig))
            ErrorLog("Could not add AI::findMineToWorkAt hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AI::findKOIntruder_town), &SquadAutonomy::findKOIntruder_town_hook, &SquadAutonomy::findKOIntruder_town_orig))
            ErrorLog("Could not add AI::findKOIntruder_town hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AI::findDisabledAlly), &SquadAutonomy::findDisabledAlly_hook, &SquadAutonomy::findDisabledAlly_orig))
            ErrorLog("Could not add AI::findDisabledAlly hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AI::findSomebodyToLoot), &SquadAutonomy::findSomebodyToLoot_hook, &SquadAutonomy::findSomebodyToLoot_orig))
            ErrorLog("Could not add AI::findSomebodyToLoot hook!");

        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AI::findResourceDestinationForMyLoot), &SquadAutonomy::findResourceDestinationForMyLoot_hook, &SquadAutonomy::findResourceDestinationForMyLoot_orig))
            ErrorLog("Could not add AI::findResourceDestinationForMyLoot hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AI::findResourceDestinationForMe), &SquadAutonomy::findResourceDestinationForMe_hook, &SquadAutonomy::findResourceDestinationForMe_orig))
            ErrorLog("Could not add AI::findResourceDestinationForMyLoot hook!");

        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Task_FillMachine_putStolenItemsInStorage, &SquadAutonomy::Task_FillMachine_putStolenItemsInStorage_hook, &SquadAutonomy::Task_FillMachine_putStolenItemsInStorage_orig))
            ErrorLog("Could not add Task_FillMachine_putStolenItemsInStorage hook!");


        /*
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Task_Shopping_StartAction, &SquadAutonomy::Task_Shopping_StartAction_hook, &SquadAutonomy::Task_Shopping_StartAction_orig))
            ErrorLog("Could not add Task_Shopping_StartAction hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Task_Shopping_Update, &SquadAutonomy::Task_Shopping_Update_hook, &SquadAutonomy::Task_Shopping_Update_orig))
            ErrorLog("Could not add Task_Shopping_StartAction hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::BuildingFinderClass_getNearest, &SquadAutonomy::BuildingFinderClass_getNearest_hook, &SquadAutonomy::BuildingFinderClass_getNearest_orig))
            ErrorLog("Could not add BuildingFinderClass_getNearest hook!");
        */
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AI::AIResultsCacher::runTargetFinder), &SquadAutonomy::runTargetFinder_hook, &SquadAutonomy::runTargetFinder_orig))
            ErrorLog("Could not add AI::AIResultsCacher::runTargetFinder hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&OrdersReceiver::clearCurrentGoal), &SquadAutonomy::clearCurrentGoal_hook, &SquadAutonomy::clearCurrentGoal_orig))
            ErrorLog("Could not add OrdersReceiver::clearCurrentGoal hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AITaskSytem::periodicUpdate), &SquadAutonomy::periodicUpdate_hook, &SquadAutonomy::periodicUpdate_orig))
            ErrorLog("Could not add AITaskSytem::periodicUpdate hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AITaskSytem::choosePermaJob), &SquadAutonomy::choosePermaJob_hook, &SquadAutonomy::choosePermaJob_orig))
            ErrorLog("Could not add AITaskSytem::choosePermaJob hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AITaskSytem::currentActionChecks), &SquadAutonomy::currentActionChecks_hook, &SquadAutonomy::currentActionChecks_orig))
            ErrorLog("Could not add AITaskSytem::currentActionChecks hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AITaskSytem::update4Frame), &SquadAutonomy::update4Frame_hook, &SquadAutonomy::update4Frame_orig))
            ErrorLog("Could not add AITaskSytem::update4Frame hook!");
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AITaskSytem::runGoals), &SquadAutonomy::runGoals_hook, &SquadAutonomy::runGoals_orig))
        ErrorLog("Could not add runGoals hook!");*/
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AITaskSytem::chooseGoalFrom), &SquadAutonomy::chooseGoalFrom_hook, &SquadAutonomy::chooseGoalFrom_orig))
        ErrorLog("Could not add chooseGoalFrom hook!");*/
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AITaskSytem::chooseGoal), &SquadAutonomy::chooseGoal_hook, &SquadAutonomy::chooseGoal_orig))
        ErrorLog("Could not add AITaskSytem::chooseGoal hook!");*/
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AITaskSytem::runGOAP) , &SquadAutonomy::runGOAP_hook, &SquadAutonomy::runGOAP_orig))
        ErrorLog("Could not add AITaskSytem::runGOAP hook!");*/
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AITaskSytem::_NV_setCurrentGoal), &SquadAutonomy::_NV_setCurrentGoal_hook, &SquadAutonomy::_NV_setCurrentGoal_orig))
        ErrorLog("Could not add AITaskSytem::_NV_setCurrentGoal hook!");*/
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(KenshiLib::GetRealAddress(&AITaskSytem::setTaskExpiryTimer), &SquadAutonomy::setTaskExpiryTimer_hook, &SquadAutonomy::setTaskExpiryTimer_orig))
        ErrorLog("Could not add AITaskSytem::setTaskExpiryTimer hook!");*/

        /*
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Package_HangAroundBar_signalStart, &SquadAutonomy::Package_HangAroundBar_signalStart_hook, &SquadAutonomy::Package_HangAroundBar_signalStart_orig))
            ErrorLog("Could not add Package_HangAroundBar::signalStart hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Package_HangAroundBar_signalEnd, &SquadAutonomy::Package_HangAroundBar_signalEnd_hook, &SquadAutonomy::Package_HangAroundBar_signalEnd_orig))
            ErrorLog("Could not add Package_HangAroundBar::signalEnd hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Package_HangAroundBar_activateAndSetup, &SquadAutonomy::Package_HangAroundBar_activateAndSetup_hook, &SquadAutonomy::Package_HangAroundBar_activateAndSetup_orig))
            ErrorLog("Could not add Package_HangAroundBar::activateAndSetup hook!");
        */
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Package_WanderingTrader_signalStart, &SquadAutonomy::Package_WanderingTrader_signalStart_hook, &SquadAutonomy::Package_WanderingTrader_signalStart_orig))
            ErrorLog("Could not add Package_WanderingTrader::signalStart hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Package_WanderingTrader_signalEnd, &SquadAutonomy::Package_WanderingTrader_signalEnd_hook, &SquadAutonomy::Package_WanderingTrader_signalEnd_orig))
            ErrorLog("Could not add Package_WanderingTrader::signalEnd hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Package_WanderingTrader_activateAndSetup, &SquadAutonomy::Package_WanderingTrader_activateAndSetup_hook, &SquadAutonomy::Package_WanderingTrader_activateAndSetup_orig))
            ErrorLog("Could not add Package_WanderingTrader::activateAndSetup hook!");
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Package_WanderingTrader_clearMissionTown, &SquadAutonomy::Package_WanderingTrader_clearMissionTown_hook, &SquadAutonomy::Package_WanderingTrader_clearMissionTown_orig))
            ErrorLog("Could not add Package_WanderingTrader::Package_WanderingTrader_clearMissionTown hook!");*/
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Task_MoveToDoor_Gate_ChooseSide_gatePosition, &SquadAutonomy::Task_MoveToDoor_Gate_ChooseSide_gatePosition_hook, &SquadAutonomy::Task_MoveToDoor_Gate_ChooseSide_gatePosition_orig))
            ErrorLog("Could not add Task_MoveToDoor_Gate_ChooseSide_gatePosition hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Task_ManTheGate_Update, &SquadAutonomy::Task_ManTheGate_Update_hook, &SquadAutonomy::Task_ManTheGate_Update_orig))
            ErrorLog("Could not add Task_ManTheGate_Update hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Task_ManTheGate_FindGate, &SquadAutonomy::Task_ManTheGate_FindGate_hook, &SquadAutonomy::Task_ManTheGate_FindGate_orig))
            ErrorLog("Could not add Task_ManTheGate_FindGate hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Task_OpenDoor_StartAction, &SquadAutonomy::Task_OpenDoor_StartAction_hook, &SquadAutonomy::Task_OpenDoor_StartAction_orig))
            ErrorLog("Could not add Task_OpenDoor_StartAction hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::Task_OpenDoor_Update, &SquadAutonomy::Task_OpenDoor_Update_hook, &SquadAutonomy::Task_OpenDoor_Update_orig))
            ErrorLog("Could not add Task_OpenDoor_Update hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::SpeedSelector_getMoveSpeed, &SquadAutonomy::SpeedSelector_getMoveSpeed_hook, &SquadAutonomy::SpeedSelector_getMoveSpeed_orig))
            ErrorLog("Could not add SpeedSelector_getMoveSpeed hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(SquadAutonomy::EscMenu_openedOtherWindows, &SquadAutonomy::EscMenu_openedOtherWindows_hook, &SquadAutonomy::EscMenu_openedOtherWindows_orig))
            ErrorLog("Could not add EscMenu hook!");
        /*if (KenshiLib::SUCCESS != KenshiLib::QueueHook(TaskPathfinder_Node_solve, &SquadAutonomy::TaskPathfinder_Node_solve_hook, &SquadAutonomy::TaskPathfinder_Node_solve_orig))
            ErrorLog("Could not add TaskPathfinder_Node_solve hook!");
        if (KenshiLib::SUCCESS != KenshiLib::QueueHook(TaskRepertoire_hasTask, &SquadAutonomy::TaskRepertoire_hasTask_hook, &SquadAutonomy::TaskRepertoire_hasTask_orig))
            ErrorLog("Could not add TaskRepertoire_hasTask hook!");*/

        Shopping::hook();


        KenshiLib::ApplyQueuedHooks();
    }

}


//void (*load)(class SaveManager*, const std::string &);
__declspec(dllexport) void startPlugin()
{
    
    auto versionInfo = KenshiLib::GetKenshiVersion();
    auto platform = versionInfo.GetPlatform();
    auto version = versionInfo.GetVersion();
    auto baseAddr = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));

    
    SquadAutonomy::init(platform, version, baseAddr);
    SquadAutonomy::hook();
    
    DebugLog("Mod started");
}

