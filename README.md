# bitternline

Planning and running a solar saltworks. Seawater is let into a train of shallow ponds, the sun
and wind take its water, and as it strengthens it lays down first carbonate, then gypsum, then
the salt the works is for, in the crystallizers. What is left after the salt is the bittern.
bitternline follows that brine from the intake to the bittern: its strength and chemistry, the
evaporation the site's weather gives, the ponds a year's salt needs, what a works can make, and
how it runs day by day through a year.

It is a C++20 library with a command line program over it.

## Building

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

The `release` preset builds the program without the tests; `sanitize` builds the tests with the
address and undefined behaviour sanitizers; `coverage` builds them for gcovr. Catch2 3.8.0 is
fetched for the tests.

## The commands

| group | command | what it gives |
|-------|---------|---------------|
| brine | `convert` | a strength in degrees Baume, specific gravity, g/kg, g/L and kg/m3 |
| | `correct` | a hydrometer read in warm or cold brine, corrected to its reference |
| | `composition` | the ions of seawater, or of the brine it leaves at a strength |
| | `evaporate` | a cubic metre of seawater taken through the strengths of a pond train |
| | `minerals` | where each mineral starts to come out of evaporating seawater |
| | `activity` | how hard a brine holds its water, and when damp air stops it drying |
| | `mix` | brines from several ponds poured together, and what they lay down |
| | `rain` | what rain does to a pond's brine, and to the salt on its floor |
| weathering it | `storm` | how deep to keep a crystallizer's brine against a storm |
| | `settling` | the silt and clay an intake pond holds back |
| | `tide` | the hours a day the tide lets seawater into the intake, and how much |
| | `winter` | brine stored deep through the wet months, and the strength it is drawn at |
| weather | `climate` | a site's climate month by month |
| | `penman` | a pond's evaporation month by month by Penman's equation |
| | `season` | the months that dry a pond, and the longest run of them |
| | `temperature` | how warm a pond's brine runs, month by month |
| | `pan` | Penman's evaporation set beside a site's pan readings |
| | `risk` | how a record of years of rain would have gone for a pond |
| the works | `design` | the ponds a year's salt needs on a site's climate |
| | `ponds` | the ponds of a works file in the order brine runs through them |
| | `capacity` | the salt a works can make, and the ponds that hold it back |
| | `seepage` | what leaks through a pond's clay floor, and the salt it takes |
| | `simulate` | a works run day by day through a year of its weather |
| | `freeboard` | how high a dike must stand above the brine in a wind |
| | `pump` | the head, power and energy to pump seawater or brine |
| | `sluice` | brine let between ponds over a weir or through a gate |
| salt | `harvest` | a season's salt from the crystallizer floor to the stockpile |
| | `purity` | the make up of salt as lifted from a crystallizer |
| | `wash` | salt washed of its bittern, and what washing costs |
| | `grade` | the grades of salt a crystallizer's crop is fit for |
| | `iodize` | the iodate or iodide to add, and the dosing to add it |
| | `forecast` | the months a works' crystallizers will be harvested |
| | `rotation` | the order and days a works' crystallizers are harvested in |
| | `stack` | a stockpile of salt, the ground it takes and what rain carries off it |
| | `compare` | sites set side by side for making salt |
| | `scenario` | a site's climate changed, written as a new table |
| building it | `liner` | the clay a pond's floor needs to hold its seepage down |
| | `dikes` | the earth in the dikes of a works |
| | `survey` | what a survey of a pond's floor says of working it |
| | `lifts` | where brine runs down between ponds and where it must be pumped up |
| | `cost` | what running a works costs in a year, and a tonne |
| | `carbon` | the carbon dioxide a works puts into the air, a year and a tonne |
| | `expand` | the ponds to enlarge to make more salt, and by how much |
| moving it | `haul` | the trucks to carry a year's salt from the stockpile, and their diesel |
| | `conveyor` | the salt a belt conveyor carries, and the power it takes |
| | `ship` | the ships to carry a year's salt from the jetty, and their time at the berth |
| the bittern | `bittern` | what the bittern carries out, and what more evaporation lays down |
| | `outfall` | the mixing bittern needs before it goes back to the sea |
| | `byproducts` | what a works could draw off besides its salt |
| the log | `log` | a log of hydrometer readings, corrected and checked pond by pond |
| | `levels` | the evaporation a pond's falling level shows, beside Penman's |
| | `check` | a works file reviewed for what will hurt it |
| | `budget` | a year's water and salt balance for a works |
| | `biology` | the life each pond's brine supports, and what it does for the works |
| | `sensitivity` | the salt a works makes when its weather or its ponds differ |
| | `report` | a works written up as a Markdown document |
| | `explain` | short notes on the ideas the program rests on |
| | `units` | the units each kind of quantity may be written in |
| | `completion` | a bash completion script for the program's commands and options |

`bitternline help COMMAND` says what each one does and takes. Most take `--json` for a document
whose keys name their units, and the tables take `--csv`. The program exits 0 when done, 1 when
its input cannot be used, 2 when it is called wrongly, and 3 when it has something to report,
such as a works that makes less salt than it is asked for.

## A session

```sh
$ bitternline convert 25.7
strength          25.70 Be
specific gravity  1.2154 at 20 C
salinity          275.5 g/kg
in a litre        334.2 g at 20 C
density           1213.2 kg/m3 at 20 C

$ bitternline minerals
the minerals seawater lays down at 25 C, in the order they start

mineral     formula      starts at Be  crystal kg/m3
calcite     CaCO3                 6.1           2710
gypsum      CaSO4.2H2O           11.8           2310
halite      NaCl                 25.4           2165
epsomite    MgSO4.7H2O           35.6           1680
sylvite     KCl                  36.7           1990
carnallite  KMgCl3.6H2O          37.1           1600
bischofite  MgCl2.6H2O           37.3           1560

$ bitternline capacity examples/south-lagoon.ini
south lagoon saltworks on the weather of south lagoon

pond  stage         area ha  water activity  net evaporation mm  water off m3/m3  serves m3  used %
I1    intake           60.0           0.976                1311            0.309    2543171      95
P1    concentrator     70.0           0.958                1274            0.322    2772553      73
P2    concentrator     38.0           0.921                1197            0.145    3128121      56
P3    concentrator     22.0           0.862                1066            0.079    2986536      58
P4    concentrator     17.0           0.784                 873            0.036    4137875      42
C1    crystallizer      9.0           0.696                 627            0.062     911522      64
C2    crystallizer      9.0           0.696                 627            0.062     911522      64
C3    crystallizer      9.0           0.696                 627            0.062     911522      64
B1    bittern           4.0           0.605                 344            0.012    1148317     152

seawater    2.54 million m3 a year
salt        33665 t a year, 19.29 kg a m3
held back   between 3.5 and 4.2 Be
running     the year round
seeps away  the salts of 0.80 million m3 of seawater, 31 per cent of the intake
asked for   30000 t, of which it makes 112 per cent

$ bitternline purity
salt from a crystallizer worked from 25.7 to 29.0 Be, dried as lifted

sodium chloride  97.38 %
calcium          0.277 %
magnesium        0.257 %
sulphate         0.990 %
potassium        0.080 %
insoluble        0.200 %
bittern held     9.0 % of the crust as lifted

$ bitternline outfall 30
bittern        30.0 Be (1.2609 sg, 326.8 g/kg)
mixed into     145 parts of seawater by weight, 178 m3 a m3
comes to       37.17 g/kg, 2.0 over the sea
still heavier  1.43 kg/m3, so it sinks to the bed

$ bitternline tide examples/delta-flats.ini --day 1
tide        M2 0.60 m, S2 0.20 m, K1 0.10 m, O1 0.05 m about 0.00 m
gate        sill at -0.40 m, intake held at -0.40 m
sea         from -0.81 to 0.95 m over 29 days
hours open  18.1 a day, 15.8 at neaps, 22.1 at springs
let in      62293 m3 a day through 0.50 m2, 60080 on the least day
on day 1    open 00:00 to 04:18, 08:26 to 16:12, 20:18 to 24:00
to let in   16416 m3 every day, an opening of 0.14 m2
```

## Files

A climate table is comma separated, one row a month, with `month`, `temperature c`,
`humidity %`, `wind m/s`, `sunshine h` or `radiation mj/m2`, `rain mm` and optionally `pan mm`.
Lines like `# latitude: 37.5` give the site, its latitude, elevation and the height the wind was
measured at. See `examples/south-lagoon.csv`.

A works file has a `[works]` section naming the works, its climate table, the intake's strength
and the salt it is asked for, with `sea`, the sea's mean level above the works' datum, and for a
works filled on the tide its gate's `tide` amplitudes, `sill` and opening as `gate`, and a
`[pond NAME]` section for each pond:

```ini
[pond P4]
stage = concentrator     ; intake, concentrator, crystallizer or bittern
area = 17 ha
depth = 0.4              ; metres unless a unit is given
in = 20                  ; degrees Baume unless a unit is given
out = 25
feeds = C1, C2, C3
seepage = 1mm/d
```

## The model

- Seawater is Millero's 2008 reference composition, its major ions kept.
- Each mineral comes out when the product of its ions' molalities passes a conditional
  solubility product fitted to where McCaffrey, Lazar and Holland (1987) saw it start in
  evaporating seawater, and warm brine holds more of each, as its salt's solubility in water does.
- Density follows salinity through seawater's and halite saturation's, and degrees Baume are on
  the American scale, 145 - 145/sg, unless the rational one is asked for.
- Water activity comes from an osmotic coefficient fitted to sodium chloride, with a term for the
  doubly charged ions of a magnesium bittern.
- Evaporation is Penman's, with FAO 56's radiation and Calder and Neal's brine form.
- Seepage is Darcy's law through the clay floor, scaled for the brine's weight and viscosity.
