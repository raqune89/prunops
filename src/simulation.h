#pragma once

#include "models.h"

namespace prun {

class SimulationEngine {
public:
    static double fertilityEfficiency(double rawFertility);
    static double expertMultiplier(int experts);
    static double workforceSatisfaction(bool essentialsMet, bool lux1, bool lux2);
    static std::array<int, WorkforceCount> habitationCapacity(const QString &ticker);

    // Environmental extra build materials per building instance on this planet.
    static QVector<MaterialAmount> environmentalCosts(const PlanetInfo &planet, int areaCost);

    // Full build materials for a single building instance (base + environment).
    static QVector<MaterialAmount> buildingBuildMaterials(const BuildingInfo &building, const PlanetInfo &planet);

    // Synthesizes planet-specific extraction recipes for RIG, EXT, COL.
    static QVector<RecipeInfo> recipesForBuildingOnPlanet(const BuildingInfo &building, const PlanetInfo &planet);

    // Infers live active expert counts (0-5) per expertise category on a planet
    // directly from FIO /production line Efficiency & Condition factors.
    static QHash<QString, int> inferLiveExpertsForPlanet(
        const QString &planetId,
        const CompanySnapshot &company,
        const PlanetInfo &planet,
        const GameData &data);

    // Runs full PRUNplanner-equivalent base simulation.
    static SimulationResult simulate(
        const BasePlan &plan,
        const PlanetInfo &planet,
        const GameData &data,
        const QString &exchange,
        const QString &buyMode,
        const QString &sellMode,
        const QHash<QString, int> &baselineBuildings = {},
        const QHash<QString, double> &ownedInventory = {},
        double shipWeightCap = 500.0,
        double shipVolumeCap = 500.0,
        bool includeCoreInShopping = false);
};

} // namespace prun
