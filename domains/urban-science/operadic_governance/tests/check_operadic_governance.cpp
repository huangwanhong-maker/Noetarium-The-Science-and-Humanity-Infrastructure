#include "urban/operadic_governance/participatory_budget_choice.hpp"

#include <cmath>
#include <iostream>

int main() {
    using namespace urban::operadic_governance;

    const auto gov = audit_urban_operadic_governance(10.0, 12.0, 18.0);
    if (!gov.citywide_dsic_preserved || gov.neighborhoods_funded != 2 ||
        std::abs(gov.total_net_surplus - 8.0) > 1e-12 ||
        std::abs(gov.total_clarke_revenue - 7.0) > 1e-12 ||
        gov.paradox_has_winner || std::abs(gov.paradox_curl_fraction - 1.0) > 1e-12 ||
        !gov.single_peaked_acyclic || gov.single_peaked_median_winner != 1 ||
        gov.balanced_curl_energy > 1e-12) {
        std::cerr << "Urban operadic governance check failed\n";
        return 1;
    }

    std::cout << "check_urban_operadic_governance PASSED (2/3 funded DSIC rev=7, Condorcet 100% vs Black winner=1)\n";
    return 0;
}
