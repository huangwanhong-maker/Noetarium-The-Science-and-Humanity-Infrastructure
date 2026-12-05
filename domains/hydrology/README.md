# Hydrology

*Catchments, soil-water storage, channel routing, lake bifurcations, and urban stormwater runoff as a height-3 bridge over `geography` and `meteorology` ([ADR 0213](../../development/decisions/0213-natural-domains-and-canonical-reconstruction.md)).* Status: **draft**.

## Scope

- **Catchment water balance:** Strictly mass-conserving HBV-style soil-moisture bucket and fast/slow runoff reservoirs ($\Delta S = P - E - Q$ verified to machine precision).
- **Channel routing:** Muskingum-Cunge and linear-reservoir routing along directed river/drainage reach graphs.
- **Carpenter's lake phosphorus bifurcation:** $\frac{dP}{dt} = L - s P + r \frac{P^q}{m^q + P^q}$ with exact analytical fold thresholds ($L_{\mathrm{olig}}, L_{\mathrm{eutr}}$) and hysteresis verification.
- **Hydrological skill & naive baselines:** Nash-Sutcliffe Efficiency (NSE) and Kling-Gupta Efficiency (KGE) scored explicitly against climatological-mean and persistence baselines (*Models of the Dynamics of Nature*, §1.4 & Part 5).
- **Urban stormwater pulse bridge:** Impervious-fraction runoff generator driving coupled urban event-flow and flood-resilience inquiries.
