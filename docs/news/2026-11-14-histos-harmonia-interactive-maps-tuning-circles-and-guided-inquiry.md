# Histos Harmonia adds interactive tuning circles and guided historical inquiry

14 November 2026 · Research News

**Summary:** Noetarium has redesigned Histos Harmonia around an expansive historical map and dedicated pages for listening, questioning and presentation. Readers can explore musical intervals through an interactive tuning circle, record their own interpretations before revealing the archive’s account, and follow connections between objects while keeping each claim’s evidential status visible.

A musical tuning can now be explored as a circle that sounds when touched. A historical question opens a page where readers can write their own interpretation before comparing it with the record. These are central additions in the latest redesign of Histos Harmonia, Noetarium’s workspace for studying historical objects and their relationships.

Committed on 14 November, the update changes how readers move through the application introduced earlier that day. The map now occupies the main page, with actions arranged around a selected object. Listening, inquiry and presentation each receive a dedicated space, giving activities previously housed in a side panel room for their own diagrams and interactions. [Release notes](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/5c2b56964983a3c4c93ed10fcef7273a9a1ac035/development/release-notes/2026-11-14.md).

The first record, *Tuning and temperament*, remains a demonstration containing 245 model-generated proposals awaiting verification against sources. The redesign preserves the distinction between proposed, attested and established material: the default view still opens with a notice explaining that nothing in this record is established yet.

![Histos Harmonia’s redesigned map shows a selected historical object, connecting threads, a ring of actions and an explanatory card.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/5c2b56964983a3c4c93ed10fcef7273a9a1ac035/assets/gallery/histos-harmonia-02-the-map.jpg)

*The map brings navigation and activities onto the selected object. The historical relationships shown belong to the proposed demonstration record; connecting lines do not establish historical influence or independence. Screenshot: Noetarium, MIT licence.*

Selecting an object draws its recorded ties across the map and brings the relevant places into view. A ring offers actions such as Practise, Inquire, Present and Examine. An adjacent card describes the object and repeats those choices in words, alongside names that lead to related objects.

Places containing several objects open a fan of choices. As readers move between them, a trail records the objects visited so they can return to an earlier point. Search accepts names in different scripts, while the timeline and dependency diagram retain the same selection.

The map also makes certain comparisons more visible. Double lines connect objects that address a shared problem where the record contains no path of dependence between them. This is an invitation to investigate a comparison, rather than evidence that the developments were historically independent. When an object lacks its own location, the interface can place it through an associated work or maker and identify that association. [Application documentation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/5c2b56964983a3c4c93ed10fcef7273a9a1ac035/applications/histos-harmonia/README.md).

The music page makes the redesign’s practical effect especially clear. Fifths form an outer circle, with major thirds on an inner ring. Colour and numerical labels show whether each interval is pure, narrower or wider than its pure ratio. Selecting a note plays its computed frequency; selecting an interval plays its two tones and displays its departure from purity.

![A dedicated music page displays quarter-comma meantone as an interactive circle of fifths and thirds beside relative string lengths.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/5c2b56964983a3c4c93ed10fcef7273a9a1ac035/assets/gallery/histos-harmonia-05-a-tuning.jpg)

*The tuning circle exposes the uneven distribution of intervals in the specified mathematical construction. The wider “wolf” fifth is marked in violet; bars at the right show relative string lengths. Screenshot: Noetarium, MIT licence.*

In the quarter-comma meantone example, most fifths are slightly narrowed, while one is markedly wider. The circle marks that “wolf” fifth as approximately 35.68 cents wider than a pure fifth. Eight of the construction’s major thirds have the pure ratio 5:4. These mathematical properties were already available in the musicology engine; the new page turns them into objects readers can select, compare and hear.

Alongside the circle, bars represent the relative string lengths corresponding to each pitch. A comparison control places the degrees of another tuning beside the first when the two have the same number of degrees, with playback for hearing one pitch followed by the other.

The page also computes a beat rate for selected intervals and draws an idealised envelope representing periodic reinforcement and cancellation of relevant harmonics. This is a calculation accompanying synthesised sound, rather than a recording of a historical instrument. It offers a concrete way to connect a numerical difference in tuning with a pattern that can be heard and examined. [Music-page implementation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/5c2b56964983a3c4c93ed10fcef7273a9a1ac035/applications/histos-harmonia/plugins/music/rooms.js).

Historical inquiry receives a similarly distinct treatment. Instead of displaying several questions together in a narrow panel, the new page presents one question at a time. Readers can enter a short response, reveal what the record says, and then continue to the next question.

![The inquiry page presents one historical question with answer cards labelled by their status and whether a relationship is inherited.](https://raw.githubusercontent.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/5c2b56964983a3c4c93ed10fcef7273a9a1ac035/assets/gallery/histos-harmonia-06-an-inquiry.jpg)

*Answer cards retain their proposed status and mark inherited context. Selecting a card continues the inquiry at the related object. Screenshot: Noetarium, MIT licence.*

The sequence asks what problem an object addressed, why that problem arose, what made it answerable, and to whom it mattered. Where relevant, it also asks who else addressed the same problem. Answer cards show the statement’s status and identify context inherited through another object. Each card can lead into a further inquiry without leaving the activity.

At the end, the page places the reader’s written thoughts beside the account they revealed. Responses are retained in the browser session. This creates an opportunity for reflection on how an interpretation changes during investigation; the update does not demonstrate an improvement in learning outcomes. [Inquiry implementation](https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure/blob/5c2b56964983a3c4c93ed10fcef7273a9a1ac035/applications/histos-harmonia/plugins/core/rooms.js).

A presentation page supports a different pace of reading. It gives an object’s name and original-script titles greater prominence, arranges related material into sections, and can display images held by the archive with their rights information. Guided exhibition paths now include a direct route into the activity associated with each stop.

The release also adds a browser-driven checking script covering navigation, search, musical controls, written responses and guided paths. These checks address software behaviour; they do not assess the historical account or establish how users learn from it.

For researchers, teachers and cultural institutions, the prospective value is the continuity between these activities. A reader can locate a question, examine a relationship, try a musical construction and return to the historical account without losing the object under study. The redesign makes that sequence more explicit. Its usefulness for documented scholarship will depend on the careful sourcing of records and evaluation with the people who use them.

**Author:** Wanhong Huang  
**Editor:** Wanhong Huang  
**Contact:** [huangwanhong@serendip.ngo](mailto:huangwanhong@serendip.ngo)

