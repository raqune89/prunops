#pragma once

#include "advisor.h"
#include "fioclient.h"
#include "flightengine.h"
#include "galaxyindex.h"
#include "models.h"
#include "planstore.h"
#include "simulation.h"
#include "updatechecker.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class Backend : public QObject {
    Q_OBJECT

    // Sync & global settings
    Q_PROPERTY(bool syncing READ syncing NOTIFY syncChanged)
    Q_PROPERTY(bool syncingGalaxy READ syncingGalaxy NOTIFY syncChanged)
    Q_PROPERTY(QString syncStatus READ syncStatus NOTIFY syncChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY syncChanged)
    Q_PROPERTY(QString companyLabel READ companyLabel NOTIFY dataChanged)
    Q_PROPERTY(QString companyCode READ companyCode NOTIFY dataChanged)
    Q_PROPERTY(QString currencyCode READ currencyCode NOTIFY settingsChanged)
    Q_PROPERTY(double uiZoom READ uiZoom WRITE setUiZoom NOTIFY settingsChanged)
    Q_PROPERTY(bool checkUpdatesOnLaunch READ checkUpdatesOnLaunch WRITE setCheckUpdatesOnLaunch NOTIFY settingsChanged)
    Q_PROPERTY(QVariantMap updateState READ updateState NOTIFY updateChanged)
    Q_PROPERTY(QVariantMap postUpdateChangelog READ postUpdateChangelog NOTIFY updateChanged)
    Q_PROPERTY(QString appVersion READ appVersion CONSTANT)
    Q_PROPERTY(QString dataDir READ dataDir CONSTANT)
    Q_PROPERTY(QString exchange READ exchange WRITE setExchange NOTIFY settingsChanged)
    Q_PROPERTY(QString buyMode READ buyMode WRITE setBuyMode NOTIFY settingsChanged)
    Q_PROPERTY(QString sellMode READ sellMode WRITE setSellMode NOTIFY settingsChanged)
    Q_PROPERTY(QString fioUsername READ fioUsername NOTIFY settingsChanged)
    Q_PROPERTY(bool hasApiKey READ hasApiKey NOTIFY settingsChanged)
    Q_PROPERTY(bool demoMode READ demoMode NOTIFY demoModeChanged)
    Q_PROPERTY(bool hasSavedLiveState READ hasSavedLiveState NOTIFY demoModeChanged)
    Q_PROPERTY(bool needsOnboarding READ needsOnboarding NOTIFY settingsChanged)
    Q_PROPERTY(QVariantMap settingsMap READ settingsMap NOTIFY settingsChanged)

    // Dashboard (View 1)
    Q_PROPERTY(QVariantMap kpis READ kpis NOTIFY dataChanged)
    Q_PROPERTY(QVariantList burnList READ burnList NOTIFY dataChanged)
    Q_PROPERTY(QVariantList fleetList READ fleetList NOTIFY dataChanged)
    Q_PROPERTY(QVariantList productionList READ productionList NOTIFY dataChanged)
    Q_PROPERTY(QVariantList repairList READ repairList NOTIFY dataChanged)
    Q_PROPERTY(QVariantMap repairSummary READ repairSummary NOTIFY dataChanged)
    Q_PROPERTY(QVariantList storageList READ storageList NOTIFY dataChanged)
    Q_PROPERTY(QVariantList haulItems READ haulItems NOTIFY haulChanged)
    Q_PROPERTY(QVariantMap haulSummary READ haulSummary NOTIFY haulChanged)
    Q_PROPERTY(QVariantList shoppingItems READ shoppingItems NOTIFY haulChanged)
    Q_PROPERTY(QVariantMap tripSummary READ tripSummary NOTIFY haulChanged)
    Q_PROPERTY(QStringList availableTickers READ availableTickers NOTIFY dataChanged)
    Q_PROPERTY(QString lastActionNotice READ lastActionNotice NOTIFY actionNoticeChanged)

    // Base Planner (View 2)
    Q_PROPERTY(QVariantList plansList READ plansList NOTIFY plansChanged)
    Q_PROPERTY(int selectedPlanIndex READ selectedPlanIndex WRITE setSelectedPlanIndex NOTIFY plansChanged)
    Q_PROPERTY(QVariantMap activePlan READ activePlan NOTIFY plansChanged)
    Q_PROPERTY(QVariantMap activeSimulation READ activeSimulation NOTIFY plansChanged)
    Q_PROPERTY(QVariantList planComparison READ planComparison NOTIFY plansChanged)
    Q_PROPERTY(QVariantList availableBuildings READ availableBuildings NOTIFY dataChanged)
    Q_PROPERTY(QVariantList activePlanRecipes READ activePlanRecipes NOTIFY plansChanged)
    Q_PROPERTY(QStringList cogcOptions READ cogcOptions CONSTANT)
    Q_PROPERTY(QStringList expertiseList READ expertiseList CONSTANT)
    Q_PROPERTY(bool subtractInventory READ subtractInventory WRITE setSubtractInventory NOTIFY plansChanged)
    Q_PROPERTY(bool diffAgainstLiveBase READ diffAgainstLiveBase WRITE setDiffAgainstLiveBase NOTIFY plansChanged)

    // Empire & Goals (View 3)
    Q_PROPERTY(QVariantMap empireSummary READ empireSummary NOTIFY plansChanged)
    Q_PROPERTY(QVariantList goalsList READ goalsList NOTIFY goalsChanged)
    Q_PROPERTY(QVariantList completedGoalsList READ completedGoalsList NOTIFY goalsChanged)
    Q_PROPERTY(int activeContractCount READ activeContractCount NOTIFY goalsChanged)
    Q_PROPERTY(QVariantList suggestedGoals READ suggestedGoals NOTIFY goalsChanged)
    Q_PROPERTY(QVariantList metricsList READ metricsList NOTIFY metricsChanged)

    // Galaxy Planet Finder (View 4)
    Q_PROPERTY(int galaxyPlanetCount READ galaxyPlanetCount NOTIFY galaxyChanged)
    Q_PROPERTY(QVariantList planetSearchResults READ planetSearchResults NOTIFY galaxyChanged)

    // Market & Recipes Explorer (View 5)
    Q_PROPERTY(QVariantList recipeLeaderboard READ recipeLeaderboard NOTIFY explorerChanged)
    Q_PROPERTY(QVariantList marketList READ marketList NOTIFY explorerChanged)

    // Multi-Leg Flight Planner & Interactive Galaxy Map (View 6 sub-tab)
    Q_PROPERTY(QVariantList flightsList READ flightsList NOTIFY flightsChanged)
    Q_PROPERTY(int selectedFlightIndex READ selectedFlightIndex WRITE setSelectedFlightIndex NOTIFY flightsChanged)
    Q_PROPERTY(QVariantMap activeFlight READ activeFlight NOTIFY flightsChanged)
    Q_PROPERTY(QVariantMap activeFlightSimulation READ activeFlightSimulation NOTIFY flightsChanged)
    Q_PROPERTY(QVariantList flightShipOptions READ flightShipOptions NOTIFY flightsChanged)
    Q_PROPERTY(QStringList flightLocationOptions READ flightLocationOptions NOTIFY flightsChanged)
    Q_PROPERTY(QVariantList activeContractsForFlight READ activeContractsForFlight NOTIFY flightsChanged)
    Q_PROPERTY(QVariantMap galaxyMapData READ galaxyMapData NOTIFY flightsChanged)

public:
    explicit Backend(const QString &dataDir = {}, const QString &envImportPath = {}, bool autoSync = false,
                     QObject *parent = nullptr);

    // Getters for Q_PROPERTY
    bool syncing() const { return m_fio.isSyncing(); }
    bool syncingGalaxy() const { return m_fio.isSyncingGalaxy(); }
    QString syncStatus() const;
    QString lastError() const { return m_fio.lastError(); }
    QString companyLabel() const;
    QString companyCode() const;
    QString currencyCode() const;
    double uiZoom() const { return m_settings.uiZoom; }
    bool checkUpdatesOnLaunch() const { return m_settings.checkUpdatesOnLaunch; }
    QVariantMap updateState() const { return m_updater.state(); }
    QVariantMap postUpdateChangelog() const { return m_postUpdateChangelog; }
    QString appVersion() const;
    QString dataDir() const { return m_store.dataDir(); }
    QString exchange() const { return m_settings.exchange; }
    QString buyMode() const { return m_settings.buyMode; }
    QString sellMode() const { return m_settings.sellMode; }
    QString fioUsername() const { return m_settings.fioUsername; }
    bool hasApiKey() const { return !m_settings.fioApiKey.isEmpty(); }
    bool demoMode() const { return m_demoMode; }
    bool hasSavedLiveState() const;
    bool needsOnboarding() const { return !m_settings.onboardingSeen && !hasApiKey() && m_plans.isEmpty() && !m_demoMode; }
    QVariantMap settingsMap() const;

    QVariantMap kpis() const { return m_kpis; }
    QVariantList burnList() const { return m_burnList; }
    QVariantList fleetList() const { return m_fleetList; }
    QVariantList productionList() const { return m_productionList; }
    QVariantList repairList() const { return m_repairList; }
    QVariantMap repairSummary() const { return m_repairSummary; }
    QVariantList storageList() const { return m_storageList; }
    QVariantList haulItems() const { return m_haulItems; }
    QVariantMap haulSummary() const { return m_haulSummary; }
    QVariantList shoppingItems() const { return m_shoppingItems; }
    QVariantMap tripSummary() const { return m_tripSummary; }
    QStringList availableTickers() const { return m_availableTickers; }
    QString lastActionNotice() const { return m_lastActionNotice; }

    QVariantList plansList() const { return m_plansList; }
    int selectedPlanIndex() const { return m_selectedPlanIndex; }
    QVariantMap activePlan() const { return m_activePlanMap; }
    QVariantMap activeSimulation() const { return m_activeSimMap; }
    QVariantList planComparison() const { return m_planComparison; }
    QVariantList availableBuildings() const { return m_availableBuildings; }
    QVariantList activePlanRecipes() const { return m_activePlanRecipes; }
    QStringList cogcOptions() const;
    QStringList expertiseList() const { return prun::expertiseCategories(); }
    bool subtractInventory() const { return m_subtractInventory; }
    bool diffAgainstLiveBase() const { return m_diffAgainstLiveBase; }

    QVariantMap empireSummary() const { return m_empireSummary; }
    QVariantList goalsList() const { return m_goalsList; }
    QVariantList completedGoalsList() const { return m_completedGoalsList; }
    int activeContractCount() const { return m_activeContractCount; }
    QVariantList suggestedGoals() const { return m_suggestedGoals; }
    QVariantList metricsList() const { return m_metricsList; }

    int galaxyPlanetCount() const { return m_galaxy.planetCount(); }
    QVariantList planetSearchResults() const { return m_planetResults; }

    QVariantList recipeLeaderboard() const { return m_recipeLeaderboard; }
    QVariantList marketList() const { return m_marketList; }

    QVariantList flightsList() const { return m_flightsList; }
    int selectedFlightIndex() const { return m_selectedFlightIndex; }
    QVariantMap activeFlight() const { return m_activeFlightMap; }
    QVariantMap activeFlightSimulation() const { return m_activeFlightSimMap; }
    QVariantList flightShipOptions() const { return m_flightShipOptions; }
    QStringList flightLocationOptions() const { return m_flightLocationOptions; }
    QVariantList activeContractsForFlight() const { return m_activeContractsForFlight; }
    QVariantMap galaxyMapData() const { return m_galaxyMapData; }

    // Setters
    void setExchange(const QString &ex);
    void setBuyMode(const QString &mode);
    void setSellMode(const QString &mode);
    void setUiZoom(double zoom);
    void setCheckUpdatesOnLaunch(bool enabled);
    Q_INVOKABLE void adjustUiZoom(double delta);
    Q_INVOKABLE void openDataDirectory() const;
    Q_INVOKABLE void checkForUpdates(bool userInitiated = true);
    Q_INVOKABLE void startUpdateInstall();
    Q_INVOKABLE void cancelUpdateDownload();
    Q_INVOKABLE void skipAvailableUpdate();
    Q_INVOKABLE void openUpdateReleasePage() const;
    Q_INVOKABLE void openGitHubRepo() const;
    Q_INVOKABLE QString fullChangelogText() const;
    Q_INVOKABLE QString diagnosticSummary() const;
    Q_INVOKABLE void copyDiagnosticSummary();
    Q_INVOKABLE void openFeedbackUrl(const QString &kind) const;
    void setSelectedPlanIndex(int idx);
    void setSubtractInventory(bool v);
    void setDiffAgainstLiveBase(bool v);

    // Sync, Settings & Onboarding / Demo Mode actions
    Q_INVOKABLE void syncNow();
    Q_INVOKABLE void syncGalaxy();
    Q_INVOKABLE void startDemoMode();
    Q_INVOKABLE void exitDemoMode();
    Q_INVOKABLE void markOnboardingSeen();
    Q_INVOKABLE void connectFioFromWalkthrough(const QString &username, const QString &apiKey, const QString &exchange);
    Q_INVOKABLE void saveSettings(const QString &username, const QString &apiKey, const QString &companyCode,
                                  const QString &homePlanet, const QString &exchange,
                                  const QString &buyMode, const QString &sellMode,
                                  double shipWeightCap, double shipVolumeCap,
                                  double roundTripSf, double roundTripFf);

    // Haul & Shopping Trip Calculator actions
    Q_INVOKABLE void addHaulItem(const QString &ticker, double qty);
    Q_INVOKABLE void adjustHaulTicker(const QString &ticker, double delta);
    Q_INVOKABLE void updateHaulItem(int index, double qty);
    Q_INVOKABLE void removeHaulItem(int index);
    Q_INVOKABLE void clearHaul();
    Q_INVOKABLE void packSurplusIntoHaul();

    Q_INVOKABLE void addShoppingItem(const QString &ticker, double qty,
                                     const QString &source = QStringLiteral("MANUAL"), int priority = 2);
    Q_INVOKABLE void adjustShoppingTicker(const QString &ticker, double delta,
                                          const QString &source = QStringLiteral("MANUAL"), int priority = 2);
    Q_INVOKABLE double shoppingQtyForTicker(const QString &ticker) const;
    Q_INVOKABLE QVariantMap materialQuickInfo(const QString &ticker) const;
    Q_INVOKABLE void requestShopPicker(const QString &ticker, double suggestedQty = 10.0,
                                       const QString &source = QStringLiteral("MANUAL"), int priority = 2);
    Q_INVOKABLE void setShoppingItemQty(int index, double qty);
    Q_INVOKABLE void adjustShoppingItemQty(int index, double delta);
    Q_INVOKABLE void removeShoppingItem(int index);
    Q_INVOKABLE void clearShoppingList();
    Q_INVOKABLE void addBurnRestockToShopping();
    Q_INVOKABLE void addPlanBuildToShopping();
    Q_INVOKABLE void addBaseFuelToShopping(int targetFf = 200, int targetSf = 500);
    Q_INVOKABLE void addRepairsToShopping(double thresholdPct = 80.0);
    Q_INVOKABLE void addRepairRowToShopping(int index);
    Q_INVOKABLE void fitShoppingToBudgetAndHold();
    Q_INVOKABLE void clearActionNotice();

    // Base Planner actions
    Q_INVOKABLE void createPlan(const QString &name, const QString &planetId);
    Q_INVOKABLE void renameSelectedPlan(const QString &name);
    Q_INVOKABLE void cloneSelectedPlan();
    Q_INVOKABLE void setShipAlias(const QString &registration, const QString &alias);
    Q_INVOKABLE void importLiveBaseAsPlan(const QString &planetId = {});
    Q_INVOKABLE void importAllLiveBases();
    Q_INVOKABLE void deleteSelectedPlan();
    Q_INVOKABLE void setPlanMeta(const QString &name, const QString &planetId, int areaLimit,
                                 bool activeInEmpire, const QString &cogcProgram, double corpBonusPct,
                                 const QString &notes);
    Q_INVOKABLE void setPlanBuildingCount(const QString &ticker, int count);
    Q_INVOKABLE void adjustPlanBuildingCount(const QString &ticker, int delta);
    Q_INVOKABLE void setPlanExpert(const QString &expertise, int level);
    Q_INVOKABLE void setPlanLuxury(int tier, int slot, bool enabled);
    Q_INVOKABLE void addPlanRecipe(const QString &buildingTicker, const QString &recipeId, double share = 1.0);
    Q_INVOKABLE void removePlanRecipe(int index);
    Q_INVOKABLE void updatePlanRecipeShare(int index, double share);
    Q_INVOKABLE void setPlanSyncLiveRecipes(bool enabled);
    Q_INVOKABLE void syncActivePlanRecipesFromLive();
    Q_INVOKABLE QVariantList recipesForBuilding(const QString &buildingTicker) const;

    // Goals & Daily Metrics actions
    Q_INVOKABLE void addGoal(const QString &phase, const QString &title, const QString &type,
                             double target, double current, bool autoLink, const QString &notes);
    Q_INVOKABLE void updateGoal(int index, const QString &phase, const QString &title, const QString &type,
                                double target, double current, bool autoLink, const QString &status,
                                const QString &notes);
    Q_INVOKABLE void adjustGoalCurrent(int index, double delta);
    Q_INVOKABLE void cycleGoalStatus(int index);
    Q_INVOKABLE void acknowledgeGoal(int index);
    Q_INVOKABLE void restoreGoal(int index);
    Q_INVOKABLE void deleteGoal(int index);
    Q_INVOKABLE void clearActiveGoals();
    Q_INVOKABLE void autoAssessGoals(bool replaceActive = true);
    Q_INVOKABLE void refreshGoalSuggestions();
    Q_INVOKABLE void acceptSuggestedGoal(int index);
    Q_INVOKABLE void acceptAllSuggestedGoals();
    Q_INVOKABLE void logTodaySnapshot(const QString &notes = {});
    Q_INVOKABLE void deleteMetric(int index);

    // Galaxy Planet Finder actions
    Q_INVOKABLE void searchPlanets(const QString &query, const QString &resourceTicker,
                                   double minConcPct, bool fertileOnly, bool normalEnvOnly,
                                   const QString &cogcFilter, int maxJumps);

    // Market & Recipes Explorer actions
    Q_INVOKABLE void filterExplorer(const QString &query, const QString &buildingFilter,
                                    const QString &tierFilter = {}, bool hideIlliquid = true,
                                    double customEfficiencyPct = 100.0);

    // Multi-Leg Flight Planner actions
    Q_INVOKABLE void setSelectedFlightIndex(int idx);
    Q_INVOKABLE void createFlight(const QString &name = {});
    Q_INVOKABLE void cloneActiveFlight();
    Q_INVOKABLE void renameActiveFlight(const QString &name);
    Q_INVOKABLE void deleteActiveFlight();
    Q_INVOKABLE void setFlightShip(const QString &shipIdOrPreset);
    Q_INVOKABLE void setFlightUseLiveState(bool live);
    Q_INVOKABLE void setFlightCustomSpecs(double wCap, double vCap, double sfCap, double ffCap,
                                          double startSf, double startFf);
    Q_INVOKABLE void addFlightStop(const QString &locationId);
    Q_INVOKABLE void moveFlightStop(int idx, int delta);
    Q_INVOKABLE void removeFlightStop(int idx);
    Q_INVOKABLE void setFlightLegFuelOverride(int stopIdx, double sfOverride, double ffOverride);
    Q_INVOKABLE void addFlightAction(int stopIdx, const QString &typeStr, const QString &ticker,
                                     double qty, double customW = 0.0, double customV = 0.0,
                                     const QString &note = {});
    Q_INVOKABLE void updateFlightActionQty(int stopIdx, int actionIdx, double qty);
    Q_INVOKABLE void removeFlightAction(int stopIdx, int actionIdx);
    Q_INVOKABLE void fillExactFuelForStop(int stopIdx);
    Q_INVOKABLE void loadBaseSurplusAtStop(int stopIdx);
    Q_INVOKABLE void unloadAllAtStop(int stopIdx);
    Q_INVOKABLE void sellAllAtStop(int stopIdx);
    Q_INVOKABLE void pairCargoDropoff(int fromStopIdx, int toStopIdx, const QString &ticker,
                                      double qty, bool isSell);
    Q_INVOKABLE void convertQuickTripToFlight();
    Q_INVOKABLE void appendContractToFlight(const QString &contractLocalId);
    Q_INVOKABLE QVariantMap resolveFlightLocation(const QString &query) const;
    Q_INVOKABLE QVariantMap previewOptimizeFlight(int startIdx, int endIdx, bool returnToStart,
                                                  bool minimizeJumps, bool respectCargoOrder) const;
    Q_INVOKABLE void applyOptimizeFlight(int startIdx, int endIdx, bool returnToStart,
                                         bool minimizeJumps, bool respectCargoOrder);

    // Floating APEX Inspector Buffer lookups (Goals, Materials, Buildings, Ships, Planets)
    Q_INVOKABLE void requestInspect(const QString &kind, const QString &id);
    Q_INVOKABLE void requestInspectGoal(int goalIndex);
    Q_INVOKABLE void navigateTo(const QString &page, const QString &query = {});
    Q_INVOKABLE QVariantMap inspectGoal(int goalIndex) const;
    Q_INVOKABLE QVariantMap inspectContract(const QString &contractLocalId) const;
    Q_INVOKABLE QVariantMap inspectMaterial(const QString &ticker) const;
    Q_INVOKABLE QVariantMap inspectBuilding(const QString &ticker) const;
    Q_INVOKABLE QVariantMap inspectShip(const QString &registration) const;
    Q_INVOKABLE QVariantMap inspectPlanet(const QString &planetId) const;

    // Direct access for CLI & tests
    const prun::GameData &gameData() const { return m_gameData; }
    const prun::CompanySnapshot &company() const { return m_company; }
    const QVector<prun::BasePlan> &plans() const { return m_plans; }

signals:
    void syncChanged();
    void settingsChanged();
    void demoModeChanged();
    void dataChanged();
    void haulChanged();
    void actionNoticeChanged();
    void plansChanged();
    void goalsChanged();
    void metricsChanged();
    void galaxyChanged();
    void explorerChanged();
    void flightsChanged();
    void inspectRequested(const QString &kind, const QString &id);
    void navigateRequested(const QString &page, const QString &query);
    void shopPickerRequested(const QString &ticker, double suggestedQty, const QString &source, int priority);
    void updateChanged();
    void updatePromptRequested();
    void postUpdateChangelogReady();

private:
    void seedFallbackGameDataIfEmpty();
    void reloadFromCache();
    void recomputeAll();
    void recomputeDashboard();
    void recomputeHaul();
    void recomputePlans();
    void recomputeGoals();
    void recomputeMetrics();
    void recomputeExplorer();
    void recomputeFlights();
    void rebuildGalaxyMapData(const prun::FlightSimResult &activeSim);

    prun::PlanetInfo resolvePlanet(const QString &planetId) const;
    QHash<QString, double> aggregateOwnedInventory() const;
    QHash<QString, int> liveBuildingsForPlanet(const QString &planetId) const;
    QVector<prun::RecipeAllocation> liveRecipesForPlanet(const QString &planetId) const;
    void applyLiveRecipesToSyncedPlans();
    QVariantMap simulationToVariant(const prun::SimulationResult &sim) const;

    prun::PlanStore m_store;
    prun::FioClient m_fio;
    prun::UpdateChecker m_updater;
    prun::AppSettings m_settings;
    prun::GameData m_gameData;
    prun::CompanySnapshot m_company;
    prun::GalaxyIndex m_galaxy;

    QVector<prun::BasePlan> m_plans;
    QVector<prun::GoalItem> m_goals;
    QVector<prun::DailyMetric> m_metrics;
    QVector<prun::HaulItem> m_haul;
    QVector<prun::ShoppingItem> m_shopping;
    QVector<prun::FlightPlan> m_flights;
    int m_selectedPlanIndex = 0;
    int m_selectedFlightIndex = 0;
    bool m_subtractInventory = true;
    bool m_diffAgainstLiveBase = true;
    bool m_demoMode = false;

    struct LiveStateBackup {
        bool valid = false;
        prun::AppSettings settings;
        prun::GameData gameData;
        prun::CompanySnapshot company;
        prun::GalaxyIndex galaxy;
        QVector<prun::BasePlan> plans;
        QVector<prun::GoalItem> goals;
        QVector<prun::DailyMetric> metrics;
        QVector<prun::HaulItem> haul;
        QVector<prun::ShoppingItem> shopping;
        QVector<prun::FlightPlan> flights;
        int selectedPlanIndex = 0;
        int selectedFlightIndex = 0;
        bool subtractInventory = true;
        bool diffAgainstLiveBase = true;
        prun::PlanetFilter lastPlanetFilter;
        QString explorerQuery;
        QString explorerBuildingFilter;
        QString explorerTierFilter;
        bool explorerHideIlliquid = true;
        double explorerEffPct = 100.0;
        QString lastActionNotice;
    };
    LiveStateBackup m_liveBackup;

    // Cached QML-ready properties
    QVariantMap m_kpis;
    QVariantList m_burnList;
    QVariantList m_fleetList;
    QVariantList m_productionList;
    QVariantList m_repairList;
    QVariantMap m_repairSummary;
    QVariantList m_storageList;
    QVariantList m_haulItems;
    QVariantMap m_haulSummary;
    QVariantList m_shoppingItems;
    QVariantMap m_tripSummary;
    QStringList m_availableTickers;
    QString m_lastActionNotice;
    QVariantMap m_postUpdateChangelog;

    void setActionNotice(const QString &msg);

    QVariantList m_plansList;
    QVariantMap m_activePlanMap;
    QVariantMap m_activeSimMap;
    QVariantList m_planComparison;
    QVariantList m_availableBuildings;
    QVariantList m_activePlanRecipes;
    QVariantMap m_empireSummary;

    QVariantList m_goalsList;
    QVariantList m_completedGoalsList;
    int m_activeContractCount = 0;
    QVector<prun::SuggestedGoal> m_rawSuggestions;
    QVariantList m_suggestedGoals;
    QVariantList m_metricsList;

    prun::PlanetFilter m_lastPlanetFilter;
    QVariantList m_planetResults;

    QString m_explorerQuery;
    QString m_explorerBuildingFilter;
    QString m_explorerTierFilter;
    bool m_explorerHideIlliquid = true;
    double m_explorerEffPct = 100.0;
    QVariantList m_recipeLeaderboard;
    QVariantList m_marketList;

    QVariantList m_flightsList;
    QVariantMap m_activeFlightMap;
    QVariantMap m_activeFlightSimMap;
    QVariantList m_flightShipOptions;
    QStringList m_flightLocationOptions;
    QVariantList m_activeContractsForFlight;
    QVariantMap m_galaxyMapData;
};
