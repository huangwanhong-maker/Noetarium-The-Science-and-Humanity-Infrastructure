# Urban Studio adds tools to study unpaid work, care needs and social ties

13 November 2026 · Research News

**Summary:** Noetarium has extended Urban Studio with tools for analysing daily time use, valuing unpaid work and exploring future care needs. A European example connects survey averages with demographic scenarios, while new sociology and social-provision libraries support research into how time, work and relationships sustain everyday life.

How much of a day goes to paid work, how much to caring for others, and what happens when an ageing population needs more support? Noetarium’s latest update brings these questions into Urban Studio through a new plug-in, *Time, care and provision*.

Committed on 13 November, the release adds eight tools spanning time use, unpaid work, time poverty, healthy life years, care scenarios, labour-market flows and social networks. It also establishes implemented libraries for sociology and social provision, extending the project’s study of cities to the daily lives and relationships of the people within them. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/133ed24dc007809943bad8acd60ef3f6081ca245/development/release-notes/2026-11-13.md).

The supplied example, *Time and care in Europe*, combines seven Eurostat datasets. Its time-use analysis compares women’s and men’s average days across 18 countries, using the HETUS 2010 survey round. Despite that label, the national surveys were conducted between 2008 and 2015; they describe an earlier period rather than present-day routines. [Eurostat’s survey documentation](https://ec.europa.eu/eurostat/en/web/microdata/collections-research/harmonised-european-time-use-surveys).

![Urban Studio compares women’s and men’s average days across eighteen countries, with the results and assumptions beside the chart.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/133ed24dc007809943bad8acd60ef3f6081ca245/assets/gallery/urban-studio-provision-01-the-days.jpg)

*Each point represents a country-and-sex average day, compared through the relative allocation of time among eight activity groups. Screenshot: Noetarium, MIT licence. Data: Eurostat, HETUS 2010 round, CC BY 4.0.*

The analysis starts with a simple constraint: every day contains 1,440 minutes. Adding an hour to one activity means taking time from something else. The software therefore compares activities as parts of a whole, using their ratios, and displays similarities and differences between the resulting daily patterns.

In the project’s analysis, household and family care is the activity that most strongly separates women’s and men’s patterns in 16 of the 18 countries. These are comparisons of published survey averages, including people who reported none of an activity. They do not describe every individual’s day or establish why the differences arise. [Methods and interpretation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/133ed24dc007809943bad8acd60ef3f6081ca245/domains/sociology/theory/time-and-relations.md).

The underlying minutes give the comparison a more familiar scale. In Norway, the recorded averages for household and family care are 202 minutes a day for women and 145 for men. In Türkiye, they are 276 and 53 minutes. The plug-in’s displayed percentages—about 58% and 84%, respectively—divide women’s average by the sum of the two averages. They are not population-weighted estimates of each country’s total unpaid work.

Users can also attach a declared hourly wage to those hours to calculate a replacement-cost estimate. Changing the wage changes the valuation without changing the recorded time. This makes the monetary assumption visible and provides a way to discuss work that takes place outside paid employment. The broader library supports alternative valuation methods, while the example uses one generalist replacement wage.

The care tool moves from daily routines to demographic scenarios. It combines population counts and projections with reported severe limitations in usual activities, treating that limitation as a proxy for care need. In the supplied EU27 scenario, the estimated number meeting this proxy rises from about 28.0 million in 2024 to 34.3 million in 2050—roughly 22%.

![Stacked bars separate changes in the care-need proxy into contributions from population size, age structure and limitation prevalence.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/133ed24dc007809943bad8acd60ef3f6081ca245/assets/gallery/urban-studio-provision-05-care-ahead.jpg)

*The scenario separates population size, ageing and prevalence effects. Age-specific prevalence is held constant here; the chart displays the first 24 of 28 country results, with the EU aggregate reported separately. Screenshot: Noetarium, MIT licence. Data: Eurostat, CC BY 4.0.*

Within that scenario, population ageing accounts for almost all the increase. The result is conditional: it holds the 2023 age-specific limitation rates fixed, uses Eurostat’s baseline population projection and assumes no need below age 16. Converting people into care hours requires a further user-specified assumption. The output is consequently a way to explore pressures under stated conditions, rather than a forecast of actual service demand. [Care model](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/133ed24dc007809943bad8acd60ef3f6081ca245/domains/social-provision/theory/time-care-and-provision.md).

The release also implements Sullivan’s method for estimating years lived without activity limitation from life tables and survey prevalence—the approach used for Eurostat’s healthy-life-years indicator. The project reports a median absolute difference of 0.10 years from Eurostat’s published values at age 65 across 630 country–sex–year comparisons. That is a useful implementation comparison using related inputs, rather than independent clinical validation. [Eurostat’s methodology](https://ec.europa.eu/eurostat/cache/metadata/EN/hlth_hlye_esms.htm), [project comparison](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/133ed24dc007809943bad8acd60ef3f6081ca245/domains/social-provision/theory/time-care-and-provision.md).

Other tools examine movements between employment, unemployment and inactivity, or analyse recorded social ties: how contacts cluster, how groups connect and which people bridge otherwise separate circles. Researchers can also model associations between an outcome and reallocating time between activities. The latter does not establish that changing someone’s routine would cause the predicted outcome. The network and reallocation tools require users’ own tables; the European template does not supply those data.

The scientific value of bringing these methods together is the possibility of examining connected questions with their assumptions kept alongside the results. A study of employment can include unpaid responsibilities; a care scenario can distinguish population ageing from changing limitation rates; a network analysis can describe the recorded relationships through which support might travel.

Urban Studio keeps these calculations, parameters, tables and explanatory notes within a project. The release remains a draft research implementation, with public-service and commons modules, full household-production accounts and a dynamic model linking care recipients to carers still planned. Its immediate contribution is a working basis for studying provision through time, households and relationships, and for making the choices behind that analysis open to discussion. [Plug-in documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/133ed24dc007809943bad8acd60ef3f6081ca245/applications/urban-studio/plugins/provision/README.md).

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

