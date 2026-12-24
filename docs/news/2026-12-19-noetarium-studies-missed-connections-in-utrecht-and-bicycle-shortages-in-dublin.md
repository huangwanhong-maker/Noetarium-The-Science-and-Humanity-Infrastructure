# Noetarium Studies Missed Connections in Utrecht and Bicycle Shortages in Dublin

**Summary:** A one-minute train hold could have saved passengers almost 63 hours on a single February morning. In Dublin, the redistribution of eight bicycles substantially changed the reliability of local bicycle hire services.

**19 December 2026**

On 14 February 2025, a train from Gouda was due at Utrecht Centraal at 7.12 am. It arrived eight minutes late. The connecting service to Ede-Wageningen departed at 7.23.

With four minutes to walk between trains, passengers in Noetarium’s [reconstruction of the morning service](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ec20525b5d8abb223cc0a217eb22560e41432d01/domains/urban-science/reliability/utrecht.md) reached the connection at 7.24. Holding the departing train for one minute would have allowed them to board.

That morning accounts for almost the entire benefit of a proposed change to the way trains wait for connecting passengers.

Noetarium used January service records to select a rule allowing departures to wait up to 60 seconds. The researchers then replayed February’s services, combining recorded train times with simulated passenger numbers.

With 60 places available and delay costs equivalent to keeping 100 passengers waiting, the rule saved 3,832 passenger-minutes across February. Of those, 3,771 came on 14 February.

![Passenger waiting time and the cost of holding connecting trains at Utrecht Centraal](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-holding-cost.png)

*The benefit of waiting depends on passenger capacity and transfer times. Recorded services from [Rijden de Treinen](https://www.rijdendetreinen.nl/en/open-data/train-archive), CC BY 4.0.*

Excluding that morning reduces the average saving from 137 passenger-minutes to just over two per morning. Reducing available capacity to 35 places turns the saving into an average additional cost of 20 passenger-minutes.

In Dublin, the problem begins before anyone sets off.

At the start of a [morning bicycle hire simulation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/ec20525b5d8abb223cc0a217eb22560e41432d01/domains/urban-science/bikeshare/dublin.md), Clarendon Row had 31 bicycles occupying all 31 docks. Greek Street had 20 empty docks.

Noetarium compared 27,470 possible arrangements across six stations, allowing up to eight bicycles to move.

![Bicycle availability and redistribution policies during Dublin’s morning peak](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/ec20525b5d8abb223cc0a217eb22560e41432d01/assets/gallery/matter-bikes-peak.png)

*The redistribution plans use station reports from [Dublin City Council via Smart Dublin](https://data.smartdublin.ie/dataset/dublinbikes-api), Creative Commons Attribution.*

Sending all eight bicycles to Charlemont Place produced the fewest unserved requests across the network.

Distributing them among Blessington Street, Greek Street and Charlemont Place improved the least reliable pickup or return service from 50.6 to 72.1 per cent. The additional cost was an average of 1.49 unserved requests across the network.

The station reports establish how many bicycles and docks were available. Estimates of riders leaving without a bicycle or finding nowhere to return one come from the simulation.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** huangwanhong@serendip.ngo
