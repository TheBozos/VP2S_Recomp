# The game's classes

Made by tools/vp2_class_map.py from the lifted routines; the names and kinds are in bozo/decomp/classes.txt.
A child is indented under its parent; sizes in hex bytes.

2877 classes, 2644 with a known parent, 721 with a known size, 330 named; by kind: unknown 1387, state 838, view 334, ui 225, engine 90, sound 3.

```
151c80
151c90
151cb0
  151ca0
  151d60 sound sound streams size 114
  151db0 sound sound loader
  151ea0
151cc0
  151cd0
    151ce0
      151d10 engine disc reader
151d00
151d30 sound music job size 2c
151d50
151d90
151dc8
151dd8
151de8
151df8
151e08
151e40
151e60
  151d70
  151e20
    1649f0
  151e80
  151eb0
  151ed0
  151f00
  151f20
  159be0
151f38
151f60
15201c
152050 engine engine object (root)
  152060 engine size 1840/67c0/90
    152070 engine
      152090 engine
        1520c0 engine placed object size 90/a0
          152a70 engine size d0
          153700 view scene object
            151fa0 view reduced screen copy size 24f0
            1529f0 view size a0
            152e00 view size 90
            152e80 view screen feedback picture size f0
            153010 view size 12b0/e0
              152f40 view size 130
                1653d0 view empty layer size 130
              15a390 ui page scene size f0/d0
                15a24c ui
                  15a52c ui
                    15ff0c ui
                    1607cc ui
                    16821c ui
                    16ab3c ui
                    16cadc ui
                  15a93c ui
                  15acac ui
                    15bcbc ui
                    15fc7c ui
                      164e3c ui
                      16592c ui
                    16ad2c ui
                    16cbcc ui
                    16de2c ui
                    17447c ui
                  15ba1c ui
                  15bdcc ui
                  165a1c ui
                    15fe2c ui
                  165f1c ui
                    165c7c ui
                    165e4c ui
                      165d4c ui
                      16802c ui
                      16db5c ui
                  166f3c ui
                  166ffc ui
                  16739c ui
                  16748c ui
                  1675cc ui
                  16768c ui
                  16774c ui
                  16786c ui
                  1679fc ui
                    15fd4c ui
                    1606ec ui
                  167c4c ui
                    16d2fc ui
                    16e04c ui
                  167d3c ui
                    16d22c ui
                    16d8ec ui
                  167e3c ui
                    16d15c ui
                    16da8c ui
                  167f3c ui
                  16830c ui
                  16848c ui
                    169d1c ui
                    16a18c ui
                    16a28c ui
                    16a92c ui
                    16b20c ui
                    16b7ac ui
                    16b98c ui
                    16bc5c ui
                    16c8fc ui
                  16883c ui
                    16a3ac ui
                    16b40c ui
                    16b55c ui
                    16badc ui
                    16c76c ui
                  168b8c ui
                  168e5c ui
                  16926c ui
                  16932c ui
                  1693ec ui
                  169c5c ui
                  169e3c ui
                  16a00c ui
                  16a47c ui
                  16a53c ui
                  16a62c ui
                  16a6ec ui
                  16a7ac ui
                  16a86c ui
                  16aa4c ui
                  16ac2c ui
                  16adfc ui
                  16af8c ui
                  16b14c ui
                  16b32c ui
                  16b62c ui
                  16b6ec ui
                  16b8cc ui
                  16bb9c ui
                  16bd5c ui
                  16bfac ui
                  16c0bc ui
                  16c32c ui
                  16c3ec ui
                  16c5bc ui
                  16c67c ui
                  16c83c ui
                  16ca1c ui
                  16cd5c ui
                  16cf5c ui
                  16d08c ui
                  16d50c ui
                    16cc9c ui
                  16d5fc ui
                  16d6bc ui
                  16d82c ui
                  16d9bc ui
                  16dd5c ui
                  16ec9c ui
                  170edc ui
                    15aa8c ui
                      16c1dc ui
                      16ce6c ui
                      16dc6c ui
                      1719bc ui
                        17157c ui
                        17168c ui
                        17179c ui
                        1718ac ui
                  1713fc ui
                  1714bc ui
                  1740dc ui
                  1743bc ui
                  17643c ui
                15a6f0 ui fixed image size f0
                1672d0 ui camp menu backdrop size d0
              15a7a0 view battle entry: readback slices size e0
              15bc00 view boot screen rectangle size 100
              15d420 view screen zoom size d0
              1654f0 view field map view size 1690
              165630 view event texture uploader size 12b0
              165b40 ui field HUD sheet size 280
              167170 view field pause size d0
            1537e0 view offscreen target: leave
            153880 view offscreen target: enter
            1545f0 view spell-cast afterimage size 130
            154f90 view render node size 210/240/260
              1522f0 view registered collider
                152660 view solid rectangle size 250
                  163bb0 view fields solid rectangle size 260
                1526f0 view solid box size 230
                  1622a0 view collider: box size 240
                152780 view endless solid plane size 240
                  163c40 view collider: late join size 250
              152380 view registered force
                152810 view solid ball size 240
                  163cd0 view fields solid ball size 250
                1528b0 view solid capsule size 270
                  163d70 view fields solid capsule size 280
              1524b0 view particle force
                152420 view point force size 240
                  15fa70 view fading point force size 260
                152540 view fan force size 280
                  15f9e0 view fading fan force size 2a0
                1525d0 view wind force size 240
                  15fb00 view fading wind force size 260
              1533d0 view size 3a0
              153980 view placed rectangle size 260
              153ac0 view particle collider
                153a10 view sphere collider size 270
                153b60 view wall collider size 380
              153ca0 view
                153c00 view size 2b0
                153d40 view size 250
                153de0 view size 240
                153e80 view size 280
                153f20 view size 240
              153fc0 view
                16f5e0 view
              154ee0 view node with a draw list
                152b40 view procedural mesh size 2a0
                152bf0 view mesh of rings
                  152ca0 view procedural mesh: screen copy (battle) size 2a0
                  152d50 view procedural mesh: screen copy size 2a0
              155b50 view lens flare size 250
              156060 view size 220
              156210 view size 260
              1590b0 view aimed node size 2d0
                153090 view render camera size 900
                155c10 view scene light size 2d0/2e0
                  15f800 view size 2e0
              159290 view size 2d0
              159430 view
                159380 view drawn shape
                  154180 view particle emitter (field)
                    16f680 view particle emitter (battle)
                      175a20 view
                        175920 view
                      176b10 view
                      177400 view
                      177c00 view
                      1781c0 view
                      178870 view
                      178ce0 view
                      179050 view
                      179700 view
                      179b70 view
                      179ee0 view
                      17a590 view
                      17aa00 view
                      17ae30 view
                      17b6d0 view
                      17c2d0 view
                      17c870 view
                    170d30 view
                      1725d0 view
                    18a490 view
                      18a6e0 view
                  155eb0 view
                    1546d0 view model size 860/870/880
                      154dc0 view flat shadow size 8b0/8c0
                        154ca0 view flat shadow of light size 8c0
                        172b40 state unit shadow size a40
                          16e3c0 state unturned unit shadow size b00
                      1560f0 view size 880
                      1599a0 view shadow composite size 950/960
                        159880 view shadow model size 960
                      15f4b0 view size 870
                      16e500 view battle model size 860
                        16f3a0 view size 860
                        16f4c0 view size 890
                          175800 view size db0
                      1729e0 view built battle model
                        171f50 view size a00
                        1720b0 view size da0
                        173100 view size 9f0
                          173240 view size 9f0
              15f5d0 view node on a joint size 2a0
              15fb90 view
              16e620 view
                16f900 view size 2a0
              16f310 view size 260
            155cb0 view second glow filter size c0
            155d50 view glow filter size c0
            155df0 view screen clear size b0
            159010 view frame readback size 210/220
              161190 view size 220
            1597e0 view scissor size c0
            159b30 view movie player size 15e7c0
            159d10 view size 120
            159e50 view
              159db0 view depth of field size 13210
              159ee0 view depth of field: colour copy size 1b0
              159f80 view scaled picture size 24f0
              15a020 view forest haze size 18aa0
            15a0c0 view lights on a sphere size e0
            15a850 view battle entry: capture size 9a0
            15bb70 view
            15d550 view
            161230 view screen fade size 100
              1610f0 view capture fade size ab0/ac0
                1670d0 view pause frame size ac0
            1655a0 view 4:3 letterbox
            167200 ui field map panel size d0
            168f80 view
            16bf00 view
            16d460 view
            16dfb0 view
            16fb80 view double-buffered effect size 120
              16fa40 view
                174530 view size 110
              16fae0 view battle screen effect size 530
                16e750 view battle pulsing sign size 110
                16e7f0 view size 110
                16e890 view size 330
                16e940 view battle picture bars size 100
                16e9e0 view battle screen cover size 190
                16ea80 view battle camera sign size 140
                16eb20 state battle system +f0 size 1b0
                16ee30 view four swinging pictures size 140
                16ef10 view target marker size 170
                16f0a0 view battle screen colour size 120
                16f200 view battle picture effect size 130/150
                  16ebd0 view soul crush gauge size 270
                  16efb0 ui battle sprite list size 7e0
                  1708f0 view size 180
                  170fb0 view ten incoming pieces size 1350
                  171060 view size 540
                  171110 view size 4a0
                  171300 view size 170
                  171c20 view size 390
                  171cf0 view
                  171e00 view battle title pair size 130
                  172f60 view battle radar size 2280
                  1741b0 view staged battle display size 360
                  174620 view size 130
                  174ab0 view screen picture
                    174930 view fading screen picture size 180
                    1749f0 view turning screen picture size 180
                  174e30 state battle system +fc size 4d0
                  174fb0 view size 140
                  175060 view second staged display size 3f0
                  175110 view
                    174ee0 view size 2ef0
                    1751c0 view size 150
                  1753a0 state battle system +94 size 2c0
                  175450 view action points gauge size 260
                  175550 view battle notice size 190
                  1756b0 state battle target gauge size 360
                1711c0 view five screen bars size 2e0
                171260 view one screen bar size 170
                171ae0 view size 110
                171b80 view size 530
                174260 state battle system +9c size 110
                174300 state battle system +a0 size 3f0
                1746d0 view battle texture picture size 1e0
                174c30 view swelling battle sign size 290
                174ce0 state battle system +114 size 130
                175600 view size f0
                175760 state battle numbers size 4ff0
                175ba0 state battle hit counter size 130
            175290 view size 1f0
      152110 engine size 40
      152950 engine node chain size 50
        163e10 view hair / cloth chain size 70
        16f780 state battle hair / cloth chain size 70
      152f20 engine size 5b0
      153198 engine
      1531f8 engine
      15365c engine
      153780 engine size 24
      153920 engine size 18
      155020 engine size 18
      155a90 engine size 440
      156020 engine model pack size b0/c0
        163e50 engine field model pack size b0
        16f060 engine battle model pack size c0
      1591f0 engine render task stamp size 1c
      159268 engine
      1597c0 engine motion data size 80
      15a1e0 ui display record (fonts, sheets, the screen, the time and the pad) size 92c
      15a490 engine size 30
      15a6c0 ui element size 134/d8
        15a170 ui text (base) size 11c/120/118
          15a350 ui text, plain size 118
          15a450 ui text size 11c
            15a2f0 ui text, revealed letter by letter
              15a600 ui text with requests
              165bd0 ui
                165ae0 ui story text box
              167ac0 ui event message text
              16b4e0 ui scrolling text
              16ed70 ui
              176510 ui battle text with requests
            15bd70 ui boot text
            168b30 ui
            16a0b0 ui
            16a110 ui
            16acd0 ui formation text
            1748d0 ui line letter size 120
        15a1b0 ui dialogue window
          16ee00 ui
          1765a0 ui
        15a200 ui sprite frame
          15a660 ui animated sprite frame size d8
          15ad60 ui shop row
            169f60 ui
          168410 ui
          1713b0 ui
        15a420 ui scissor
        15a4b0 ui sprite
          168440 ui numbered sprite
          169f00 ui
          169f30 ui pulsing mark
          169f90 ui
          169fc0 ui
          16a5e0 ui page picture
        15a4e0 ui continue arrow
          16edd0 ui
          176570 ui
        15a690 ui pointing hand
        15a8f0 ui
        15aa20 ui image list
        15ac30 ui row highlight
          16d010 ui
        15ac60 ui two-sprite icon size 134
          15fff0 ui chest pop-up
        165c30 ui town prompt bar
        165e00 ui prompt backing
        166ef0 ui pause logo
        1670a0 ui pause bottom bar
        167560 ui camp panel
        167820 ui place name banner
        167b20 ui
        167b50 ui
        167b80 ui
        167bd0 ui ruled line
        167c00 ui
        167cf0 ui
        167df0 ui menu choice box
        167ef0 ui
        167fe0 ui uploaded mark
        1683e0 ui
        1688e0 ui detail rule
        168910 ui detail frame
        168940 ui
        168e10 ui countdown clock
        16b100 ui
        16be30 ui uploaded icon
        16c190 ui
        16c2b0 ui
        16c2e0 ui
        16c4a0 ui
        16d040 ui
        16d5b0 ui
        16d780 ui
        16d7b0 ui
        16d7e0 ui
        171ab0 ui
      15a830 engine size 18
      15a9e0 engine size 54
    153610 engine
      152130 engine
        1594d0 view mesh element: vertex colour scale size 60
      1536c0 engine size 40/48
        1536a0 view mesh element: morph size 60
        1536e0 engine size 50
        154690 view mesh element: skeleton size 54
        159210 engine size 50
          163e30 view mesh element: height grid size 50
        170e90 engine
          171f20 engine size 48
          172080 engine size 40
          172b10 engine size 260
          1730d0 engine size 810
      158fc0 engine
        1591b0 view mesh element: UV scroll size 60
        159340 view mesh element: environment map size 90
        159360 engine size 90
      170e70 engine
    1547f0 engine
      159150 engine size 68
      159170 engine size 60
      159190 engine size 310
    155ab0 engine
      155ad0 engine size 48
      155af0 engine size 24
      155b10 engine size 3c
      155b30 engine size 30
    1562b0 engine size 18
  154060 engine
    15404c engine
      16f66c engine
    154070 view particle rules (root, engine)
      1544a0 view
        154390 view
          154280 view
          157e80 view
            157d70 view
          1580a0 view
            157f90 view
      154b90 view
        154920 view
          154a30 view
            154810 view general emitter
              162330 view general emitter (field copy)
              17c970 view
      158740 view
        157c60 view
          157930 view
            157820 view
          157b50 view
            157a40 view
      158850 view
        157710 view
          157600 view
            1574f0 view
      158960 view
        1573e0 view
          1572d0 view
            1571c0 view
      158a70 view
        1570b0 view
          156720 view
            156610 view simple emitter, short records
          156fa0 view
            156e90 view
      158b80 view
        156d80 view
          156500 view simple emitter
            1563f0 view simple emitter 2
          156c70 view
            156b60 view
      158c90 view
        156a50 view
          156940 view
            156830 view
      158da0 view
        1583d0 view
          1582c0 view
            1581b0 view
      158eb0 view
        1584e0 view
          1585f0 view general emitter (battle copy)
            1562e0 view
    154258 engine
      16f758 engine
        175af8 engine
          1759f8 engine
        176be8 engine
        1774d8 engine
        177cd8 engine
        178298 engine
        178948 engine
        178db8 engine
        179128 engine
        1797d8 engine
        179c48 engine
        179fb8 engine
        17a668 engine
        17aad8 engine
        17af08 engine
        17b7a8 engine
        17c3a8 engine
        17c948 engine
      170e08 engine
        1726a8 engine
      18a568 engine
        18a7b8 engine
    1545b8 engine
      1545a8 engine
      154b78 engine
        154b68 engine
          154b58 engine
            154b48 engine
              154b38 engine
            1586f8 engine
          158708 engine
        158718 engine
      158728 engine
1521f0
  152260
  153340 size 24
    1532b0
      153220 size 24
  153580
    1534f0
      153460 size 2c
  155610
    1554f0
      155580
  1556a0
    155340
      1553d0
        155460
  155730
    1552b0
  1557c0
    155210
  155850
    1550d0
      155170
  1558e0
  155970
  155a00
152970
152980
1529b8
152ae0
  154240
    16f740
      175ae0
        1759e0
      176bd0
      1774c0
      177cc0
      178280
      178930
      178da0
      179110
      1797c0
      179c30
      179fa0
      17a650
      17aac0
      17aef0
      17b790
      17c390
      17c930
    170df0
      172690
    18a550
      18a7a0
  155e90
    152ac0
      174f90
  15931c
152af8
152b08
152b20
  151f50 size 8
  152ff4
    165484
  15a40c
    15a2c8
      15a5a8
        15ff88
        160848
        168298
        16abb8
        16cb58
      15a9b8
      15ad28
        15bd38
        15fcf8
          164eb8
          1659a8
        16ada8
        16cc48
        16dea8
        1744f8
      15ba98
      15be48
      165a98
        15fea8
      165f98
        165cf8
        165ec8
          165dc8
          1680a8
          16dbd8
      166fb8
      167078
      167418
      167508
      167648
      167708
      1677c8
      1678e8
      167a78
        15fdc8
        160768
      167cc8
        16d378
        16e0c8
      167db8
        16d2a8
        16d968
      167eb8
        16d1d8
        16db08
      167fb8
      168388
      168508
        169d98
        16a208
        16a308
        16a9a8
        16b288
        16b828
        16ba08
        16bcd8
        16c978
      1688b8
        16a428
        16b488
        16b5d8
        16bb58
        16c7e8
      168c08
      168ed8
      1692e8
      1693a8
      169468
      169cd8
      169eb8
      16a088
      16a4f8
      16a5b8
      16a6a8
      16a768
      16a828
      16a8e8
      16aac8
      16aca8
      16ae78
      16b008
      16b1c8
      16b3a8
      16b6a8
      16b768
      16b948
      16bc18
      16bdd8
      16c028
      16c138
      16c3a8
      16c468
      16c638
      16c6f8
      16c8b8
      16ca98
      16cdd8
      16cfd8
      16d108
      16d588
        16cd18
      16d678
      16d738
      16d8a8
      16da38
      16ddd8
      16ed18
      170f58
        15ab08
          16c258
          16cee8
          16dce8
          171a38
            1715f8
            171708
            171818
            171928
      171478
      171538
      174158
      174438
      1764b8
    15a76c
    16734c
  15a81c
152b30
152efc
153120
153140 view camera job size c
153630
153678
15385c
1538fc
153aa8
154230
  16f730
    175ad0
      1759d0
    176bc0
    1774b0
    177cb0
    178270
    178920
    178d90
    179100
    1797b0
    179c20
    179f90
    17a640
    17aab0
    17aee0
    17b780
    17c380
    17c920
  170de0
    172680
  18a540
    18a790
1545c8
15466c
1546b0
154794
  154e84
    154d64
    172c04
      16e484
  1561b4
  159a64
    159944
  15f574
  16e5c4
    16f464
    16f584
      1758c4
  172aa4
    172014
    172174
    1731c4
      173304
154f6c
  152bcc
  152c7c
    152d2c
    152ddc
155040
155050
155060
155070
155080
155090
1550a0
1550b0
1550c0
155bdc
155d2c
155dcc
155e6c
1562d0
  1562a0
  1562c0
158fe0
158ff8
15908c
  16120c
159140
1591d0 size a0
1591e0 size 30
15985c
159ae0
159b18
159bac
159c50
  153640
  155bec
  159c10
    152fbc
      16544c
    153160
    1531c0
    1537a0
    153940 view scene
    159230
    15d330
      15f41c
      15f980
      16027c
      160fc0
      161420
      162104
      16225c
      16488c
      1649ac
      164dd0 state along a path
        164d10 state rig along a path
        164d60 state walk along a path
      1650c0 state steps in turn
        15d680 state steps of a rig
        15e4e0 state
        161030 state
      16513c
    15da2c
    15da70
    16538c
  15a230
    15a510
      15fef0
      1607b0
      168200
      16ab20
      16cac0
    15a920
    15ac90
      15bca0
      15fc60
        164e20
        165910
      16ad10
      16cbb0
      16de10
      174460
    15ba00
    15bdb0
    165a00
      15fe10
    165f00
      165c60
      165e30
        165d30
        168010
        16db40
    166f20
    166fe0
    167380
    167470
    1675b0
    167670
    167730
    167850
    1679e0
      15fd30
      1606d0
    167c30
      16d2e0
      16e030
    167d20
      16d210
      16d8d0
    167e20
      16d140
      16da70
    167f20
    1682f0
    168470
      169d00
      16a170
      16a270
      16a910
      16b1f0
      16b790
      16b970
      16bc40
      16c8e0
    168820
      16a390
      16b3f0
      16b540
      16bac0
      16c750
    168b70
    168e40
    169250
    169310
    1693d0
    169c40
    169e20
    169ff0
    16a460
    16a520
    16a610
    16a6d0
    16a790
    16a850
    16aa30
    16ac10
    16ade0
    16af70
    16b130
    16b310
    16b610
    16b6d0
    16b8b0
    16bb80
    16bd40
    16bf90
    16c0a0
    16c310
    16c3d0
    16c5a0
    16c660
    16c820
    16ca00
    16cd40
    16cf40
    16d070
    16d4f0
      16cc80
    16d5e0
    16d6a0
    16d810
    16d9a0
    16dd40
    16ec80
    170ec0
      15aa70
        16c1c0
        16ce50
        16dc50
        1719a0
          171560
          171670
          171780
          171890
    1713e0
    1714a0
    1740c0
    1743a0
    176420
  16f9f0
  176c08
  1774f8
  177cf8
  178968
  178dd8
  1797f8
  179c68
  17a688
  17aaf8
  17c3c8
159d8c
159e2c
159f5c
159ffc
15a09c
15a13c
15a158
15a788 size 4
15a8cc
15aa00
  16743c
  16752c
  1677ec
  1683ac
  169edc
  16a0e8
  16a148
  16ae9c
  16bdfc
15aa50
  16c04c
  16cffc
  16ddfc
  170f7c
    15ab2c
      16c27c
      16cf0c
      16dd0c
      171a5c
        17161c
        17172c
        17183c
        17194c
15ab60
15ab7c
15abf8
15ac1c
15adb0
15adc0
15add0
  15ade0
    15adf0
      15ad90 state memory card check size 84
      15b9c0 size a4
      15bac0 state title screen size 318
      15baf0
        15bb20
      15be70 size 38
      15be90 engine slow loading watch size 20
15ae20
  15b9dc
  15b9f0
  15badc
  15bc7c
15aee0
  15b400
  15b490
    15ae40
      15af50
  15b520
  15b5b0
    15b2e0
  15b640
    15b130
      15b1c0
        15b250
  15b6d0
  15b760
  15b7f0
  15b880
15b910
  15b960
15b920
  15b980
15b930
  15b9a0
15b940
  15aff0
15b950
  15ae30
15bbf0
15bee0 state game object (root)
  15bef0 state
    15bf00 state game object
      15bf20 state
        15beb0 state size 1f0
        15bf50 state size 1b0
      15d4d0 state
        15d500 state
      15d5d0 state battle entry size 4c
      15d6c0 view field camera size 390
      15d6e0 view event command: set blur size 24
      15d720 state character action size 60
        15d700 state size 24
        15d740 state size 30
        15d760 state size 24
        15d780 state size 24
        15d7a0 state size 24
        15d7c0 state size 2c
        15d7e0 state size 24
        15d800 state size 24
        15d820 state size 1c
        15d840 state size 24
        15d860 state size 24
        15d880 state size 24
        15d8a0 state size 24
        15d8c0 state size 20
        15d8e0 state size 1c
        15d920 state size 40
        15dd20 state size 20
        15dda0 state
          161010 state size 38
        15ddc0 state size 24
        15dde0 state size 20
        15de00 state size 30
        15de20 state size 20
        15de40 state size 20
        15de60 state size 20
        15de80 state size 24
        15dea0 state size 24
        15dec0 state size 20
        15dee0 state size 20
        15df00 state size 20
        15df20 state size 30
        15df40 state size 34
        15df60 state size 1c
        15df80 state size 1c
        15dfa0 state size 2c
        15dfc0 state size 24
        15dfe0 state size 44
        15e000 state size 28
        15e020 state size 28
        15e040 state size 30
        15e060 state size 24
        15e080 state size 40
        15e0a0 state size 20
        15e0c0 state size 20
        15e0e0 state size 2c
        15e100 state size 2c
        15e120 state size 1c
        15e140 state size 60
        15e160 state size 1c
        15e180 state size 28
        15e1a0 state size 20
        15e1c0 state size 1c
        15e1e0 state size 20
        15e200 state size 20
        15e220 state size 20
        15e240 state size 20
        15e260 state size 20
        15e280 state size 1c
        15e2a0 state size 1c
        15e2c0 state size 20
        15e2e0 state size 20
        15e300 state size 24
          15d900 state size 34
        15e320 state size 28
        15e340 state size 34
        15e360 state size 50
        15e380 state size 40
        15e3a0 state size 50
        15e3c0 state size 20
        15e3e0 state size 30
        15e400 state size 20
        15e420 state size 70
        15e440 state size 20
        15e460 state size 1c
        15e480 state size 30
        15e4c0 state size 20
      15d940 state curved value size 3c
      15d970 state field camp menu size 5c
      15d9f0 state size 4c
      15da10 state field files size 18c
      15daa8 state
      15dc50 state
        15dc00 state file group size 1d0
          165270 state size 1d0
        15f280 state
          15f230 state size 4c
            15f1e0 state map file group size 4c
            15f3a0 state kept file group size 6c/4c
              15f2d0 state size 4c
              15f340 state size 6c
        165310 state
          1652c0 state size 38
          1654a0 state size 34
          1680e0 state menu file group size 40
          168600 state size 38
      15e520 state field loading sign size 28
      15ece0 state size 50
      15ee20 state field deletions size 428
      15ee40 state map change size 30
      15ee60 state door opening size 100
      15ef40 state timed field effect
        15ef20 state random shake size 70
        15f730 state size 20
        15fc40 state field colour change size 70
        160e80 state vibration size 30
      15f010 state size 30
      15f1b0 state
        1620e0 state event interpreter size 690
      15f400 state field files kept size 94
      15f940 state field zone
        15f8a0 state
          15f900 state box zone to touch size c0
          15f920 state box zone to press size b0
        15f960 state
          15f8c0 state round zone to touch size 80
          15f8e0 state round zone to press size 70
      15f9c0 state far model hider size 1c
      15fc20 state size 60
      160090 state event effect
        160d10 state crystal effect size 24
        166e50 state spreading marks size 1c8
      160260 state field tasks size 90
      1602f0 state leaving the field size 2c
      160e60 state field vibrations size b8
      160fa0 state playing motion size 70
      1612d0 state battle entry stages size 18
      162040 state following scenery size 40
      162060 state size 18
      162210 state playing sound
        160050 state size 60
        1621e0 state size 78/270
          15c550 state size 280/270
            15bf80 state size 280
            15dd70 state size 280
            160020 state size 280/2a0
              1621b0 state size 2a0
          162150 state size 78/7c
            15dd40 state size 7c
            1699f0 state size 7c
            169b90 state size 7c
          162180 state size 78
      162240 state field music size 1ac
      164690 state emitters of an object size 2c
      164850 state map move size 3c
      164870 state map moves size 9c
      1648d0 state shape tied to a node size b0
      164910 state
        1648f0 state size 20
        164930 state size 24
        164950 state size 70
      164970 state collision part of an event size a0
      164c00 state size 20
      164c20 state field map size e0
      164db0 state size 60
      164ef0 state size 40
      164fd0 state size 28
      165100 state field pad size 3c
      165120 state field effects size 90
      165180 state size 50/d0/28
        15c2e0 state
          15c690 state size 28
          15c820 state size 28
          15c970 state size 28
          15d070 state size 50
            15c6d0 state size 50
          15e870 view rotating effect size d0
          15eca0 state size 28
          160cd0 state size 28
          1663e0 state size 50
          166860 state size 50
          166d00 state size 50
      1651c0 state size 40
      1651e0 state
      165200 state size 18
      165220 state field object size 130
        15f460 state field object like another size 130
        161090 state field object with a body
          15f100 state field character (base) size 3c0
            15d280 state field platform
              15d370 state
                15d1d0 state field platform of an event size 660
            15ee80 state size 3c0
            160ef0 state field character with moves size 4b0
              15f660 state field character that notices the leader size 510
              15f750 state size 4b0
              164ff0 state field character size 7d0/7f0
                15f030 state field enemy size 9a0
                1603d0 state
                  160600 state size 7f0
                1608b0 state size 820
                1646e0 state field leader size 920
                169920 state
                  1695b0 state size 7f0
                  169680 state size 800
                  169760 state size 7f0
                  169850 state size 7f0
              165840 state size 510
              165ff0 state size 4d0/4e0/4f0
                15e9d0 state size 4c0
                15ef60 state size 4d0
                160320 state size 4f0
                1604a0 state size 4e0
                160550 state size 4e0
                164f20 state size 4d0
                1656e0 state size 4d0
                165790 state size 4d0
                167910 state size 510
                168150 state size 4f0
                168550 state size 4d0
                1686c0 state size 4c0
                168770 state size 4e0
                169150 state size 4d0
                169500 state size 4c0
            164c70 state piece of the map size 400/430
              1647b0 state field object with one model size 490
              168cd0 state size 430
          162080 state map scene size 320
        168670 state field object held by another size 130
      165370 state field loading size 8c
      165580 state size 20
      1658f0 state scenery the wind moves size 130
      1659e0 state field scene skip size 24
      1672b0 state size 44
      167590 ui camp menu size 17c
      167bb0 state size 1c
      168130 state field sealstone menu size 5ec
      168650 state shop screen
  15c320 view particle rules (root, field copies)
    15c330 view
      15ca10 view
        15bfb0 view
          15c860 view
      15cb20 view
        15c1d0 view
          15c0c0 view
            15c710 view
      15cc30 view
        15c440 view
          15c580 view
      15d0c0 view
        15ce50 view
          15cf60 view
            15cd40 view
      15e8c0 view
        15e650 view
          15e760 view
            15e540 view
      15ed10 view
        15eb90 view
          15ea80 view
      160d50 view
        160ab0 view
          160bc0 view sprite particles 2
            1609a0 view sprite particles
      164140 view
        163a90 view
          163650 view
            163540 view
              163430 view
          163980 view
            163870 view
              163760 view
      164250 view
        163320 view
          163210 view
            163100 view
              162ff0 view
      164360 view
        162ee0 view
          162660 view simple emitter (field copy 3)
            162550 view simple emitter (field copy 2)
              162440 view simple emitter (field copy)
          162dd0 view
            162cc0 view
              162bb0 view
      164470 view
        162aa0 view
          162990 view
            162880 view
              162770 view
      164580 view
        163e90 view
          163fa0 view general emitter (field copy 2)
      166420 view
        1661c0 view
          1662d0 view
            1660a0 view
      1668b0 view
        166640 view
          166750 view
            166530 view
      166d40 view
        166ae0 view
          166bf0 view
            1669c0 view
    15c9f0 view
      15c9b0 view
      15c9c0 view
      15c9d0 view
      15c9e0 view
      15d0b0 view
      15e8b0 view
      15ed00 view
      160d40 view
      164118 view
        1640f8 view
          1640d8 view
            1640b8 view
              1640a8 view
            1640c8 view
          1640e8 view
        164108 view
      164128 view
      1661b0 view
      1668a0 view
      166ad0 view
  167368 ui camp menu image loader size 100
15ca00
15d4b0
  15d49c
  15d5ec
  15d600
  15d98c
  15dac4
  15dc2c
    16529c
  15f2ac
    15f25c
      15f20c
      15f3cc
        15f2fc
        15f36c
  15f710
    160eb0
    160ed0
    161070
    1646c0
  15ffe0 size 8
  160080 size 10
  16030c
  1608a0
  160ea0
  1612ac
    16116c
      16714c
  1646b0
  164c48
  164f0c
  16533c
    1652ec
    1654cc
    16810c
    16862c
  16556c
  1656c0 state map change request size 50
  165bbc
  1671ec
15d4c0
15d638
  15d95c
15d650
  15d610
  1602c0
15d9c0
  1679c0
    15d9a0
    160980
    164990
    165fd0
15d9e0
  15d9d0
15db90
  15dc90
  161a80
    155f80
  161b10
    152150
  161ba0
    161960
  161c30
    1617b0
      161840
        1618d0
  161cc0
  161d50
    159c70
  161e70
    1614c0
      1615d0
  161f00
    1594f0
15f1a0
161000
161f90
  161fc0
    1597a0
161fa0
  161fe0
    159780
161fb0
  162000
    159760
162018
  161670
162028
  1614b0
163b98
164a08
  164bf0
164a28
164c3c
165360
  15dc80
  15f328
16561c
16727c
168970
16898c
168a08
168a30
  168a40
168b20
  168b10
    168af0
      168a80
        168a50
      168ad0
        168ab0 size 30
168cc0
  168cb0
    168c90
      168c60
        168c30 size 2c
168e00
  168df0
    168dd0
      168da0
        168d70 size 20
169000
1690a0
  169090
    169070
      168f00
        168f30
      169040
        169010 state map countdown size 40
169140
  169130
    169110
      1690e0
        1690b0
1694f0
  1694e0
    1694c0
      169230
      169490
        169200 ui world map
169750
169ab0
  169aa0
    169a80
      169830
        15e4a0 size 1c
      169a50
        169a20 state things put back size 104
169b50
  169b40
    169b20
      169af0
        169ac0
169bc0
169c30
  169c20
    169c00
      169bd0
        169b60 size 44
169de0
  169e00 size 120
  16a250 size 36c
  16a350 size 120
16a450
  16a370 ui camp page: Equip size 82c
  16a380
16a9f0
  16aa10 ui camp Party page object size 120
16ab10
  16aaf0 ui camp page: Party size 1cc
  16ab00
16aef0
  16af00
    16af10
      16aed0 ui camp Data page object size 4c4
  16af30 ui camp page: Data size 78
16af40
16af60
  16af50 ui camp page: Settings size 6c
  16b030
16b040
16b05c
16b0d8
16b2d0
  16b2f0 size 238
16b4b0
  16b3d0 ui camp page: Attacks size 20
  16b3e0
16b600
  16b4c0 ui camp page: Status size 38
  16b4d0
16b870
  16b890 size 120
16ba50
  16ba70 size 120
  16bd20 ui page object (mod020) size 36c
16baa0
  16ba90 ui camp page: Items size 84
  16bab0
16bf80
  1656ac
  16c4fc
    16c57c
16c060
  16c170 size 3ac
16c078
  16c088
    16be60
      16be80
        16beb0
      16c520
        16c4d0
          16c550 size 3c
  16c490
16c810
  16c728 ui camp page: Skills size 28
  16c738
16c9c0
  16c9e0 ui page object (mod022) size 238
16ce30 size a14
  16ce10 ui shop object size a14
16d3a0
  16d3b0
    16d3c0
      16d3e0
        16d410
16d4e0
16d760
  16d770
    16df10
      16df30
        16df60
16dc30
  16dc10 size 120
16dee0
16e110
  16e120
    16e130
      16e0f0 state pad record size ac
      16e180
        16e150 view battle camera size 2b0
      16e1b0
      16e1d0 state battle manager +54 size 28
      16e1f0 engine battle file loader size ac8
      16e220 state battle manager +50 size 4b8
16e210
16e270
  16fc60
    176620
    176710
    176f10
    177000
    177800
    178000
    1780f0
    178f80
    179e10
    17aca0
    17ad90
    17b540
    17bde0
    17bed0
    17c7c0
    17cfa0
    17d090
16e3a0
16e3b0
16e6b0
16e6c0
  16fb64
    16e7d4
    16e874
    16e914
    16e9c4
    16ea64
    16eb04
    16eba4
    16eeb4
    16ef94
    16f124
    16f284
      16ec54
      16f034
      170974
      171034
      1710e4
      171194
      171384
      171ca4
      171e84
      172fe4
      174234
      1746a4
      174b34
        1749b4
        174a74
      174eb4
      175034
      1750e4
      175194
        174f64
        175244
      175424
      1754d4
      1755d4
      175734
    171244
    1712e4
    171b64
    171c04
    1742e4
    174384
    174754
    174cb4
    174d64
    175684
    1757e4
    175c24
  17530c
  175c60 size 8
16e6d0 state battle object (root)
  16e6e0 state
    16e6f0 state battle scene object
      16e250 state size 6c
      16e290 state
        1728b0 state battle object (mod028 497ae0) size 1e0
        1728e0 state battle object (mod028 4acaf0) size 1a0
      16e2d0 state
        16e300 state
          16e350 state
      16e710 state battle spoken line size 58
      16e730 state screen cues of an action size 38
      16eed0 state size 194
      16f140 state size 24
      16f160 state battle manager +148 size 43c
      16f180 state battle skill
        173d50 state size 48
        173e20 state size 48
        173ef0 state size 48
        173fc0 state size 48
        174090 state battle skill of five attacks size 78
        196380 state
        196450 state
        196480 state
        1965f0 state
        196620 state
        196650 state
        196680 state
        1966b0 state
        196780 state
        1967b0 state
        196880 state
        1969f0 state
        196a20 state
        196a50 state
        196a80 state
        196c00 state
        196cd0 state
        196d00 state
        196d30 state
        196d60 state
        196e30 state
        196e60 state
        196e90 state
        196ec0 state
        196f90 state
        196fc0 state
        197090 state
        1970c0 state
        197190 state
        1971c0 state
        1971f0 state
        197220 state
        197250 state
        197280 state
        1972b0 state
        197380 state
        197450 state
        197480 state
        197600 state
        197630 state
        197700 state
        1977d0 state
        1978a0 state
        197970 state
        1979a0 state
        1979d0 state
        197a00 state
        197ad0 state
        197b00 state
        197bd0 state
        197c00 state
        197cd0 state
        197d00 state
        197d30 state
        197d60 state
        197d90 state
        197dc0 state
        197df0 state
        197ec0 state
        197f90 state
        197fc0 state
        198140 state
        198170 state
        198240 state
        198310 state
        1983e0 state
        1984b0 state
        1984e0 state
        198510 state
        198540 state
        198610 state
        198640 state
        198710 state
        198740 state
        198810 state
        198840 state
        198870 state
        1988a0 state
        1988d0 state
        198900 state
        198930 state
        198a00 state
        198ad0 state
        198b00 state
        198c80 state
        198cb0 state
        198d80 state
        198e50 state
        198f20 state
        198ff0 state
        199020 state
        199050 state
      16f1a0 state size 38
      16f1c0 state battle manager +150 size 450
      16f1e0 state
      16f2b0 state battle sound load size 44
      16f2d0 state battle sounds size 4b0
      16f2f0 state battle manager +e4 size 8c
      16f7a0 state the battle (its units: +34.. party, +44.. enemies) size 98
      16fd00 state battle model object size 370/380
        16f990 state battle animated object size 3d0/400/3f0
          16f7c0 state battle unit (base)
            172320 state battle unit
              1735a0 state size 1250
              176090 state battle unit: enemy (base) size 1760
                183b70 state
                183da0 state
                183fd0 state
                184150 state
                1842d0 state
                184450 state
                184680 state
                184800 state
                184980 state
                184b00 state
                184d30 state
                184f50 state
                185210 state
                185440 state
                1855c0 state
                1857e0 state
                185960 state
                185ae0 state
                185c60 state
                185de0 state
                185f60 state
                1860e0 state
                186310 state battle unit: an enemy (battle 0x18)
                186680 state
                1868a0 state
                186a20 state
                186cf0 state
                186f10 state
                187090 state
                187210 state
                187440 state
                187670 state
                1877f0 state
                187970 state
                187af0 state
                187dc0 state
                187fe0 state
                188340 state
                188570 state
                188840 state
                1889c0 state
                188c90 state
                188e10 state
                188f90 state
                189260 state
                189480 state
                189600 state
                189780 state
                189900 state
                189b20 state
                189d40 state
                189ec0 state
                18a040 state
                18a9d0 state
                18ad70 state
                18afa0 state
                18b120 state
                18b350 state
                18b580 state
                18b700 state
                18b880 state
                18ba00 state
                18bc30 state
                18bdb0 state
                18bf30 state
                18c0b0 state
                18c2e0 state
                18c500 state
                18c7c0 state
                18c9f0 state
                18cb70 state
                18cd90 state
                18cf10 state
                18d090 state
                18d210 state
                18d390 state
                18d510 state
                18d690 state
                18d8c0 state
                18dae0 state
                18dc60 state
                18df30 state
                18e0b0 state
                18e230 state
                18e460 state
                18e690 state
                18e810 state
                18e990 state
                18ebc0 state
                18ed40 state
                18f010 state
                18f190 state
                18f310 state
                18f490 state
                18f610 state
                18f830 state
                18f9b0 state
                18fb30 state
                18fcb0 state
                18fee0 state
                190060 state
                190290 state
                1904c0 state
                190640 state
                1907c0 state
                190940 state
                190b70 state
                190cf0 state
                190e70 state
                190ff0 state
                191220 state
                191440 state
                191700 state
                191930 state
                191ab0 state
                191cd0 state
                191e50 state
                191fd0 state
                192150 state
                1922d0 state
                192450 state
                1925d0 state
                192800 state
                192a20 state
                192ba0 state
                192e70 state
                192ff0 state
                193170 state
                1933a0 state
                1935d0 state
                193750 state
                1938d0 state
                193b00 state
                193c80 state
                193f50 state
                1940d0 state
                194250 state
                1943d0 state
                194550 state
                194770 state
                1948f0 state
                194a70 state
                194bf0 state
                194e20 state
                195050 state
                195280 state
                195400 state
                195580 state
                1957b0 state
                1959e0 state
                195b60 state
                195ce0 state
                195f00 state
                196080 state
                196200 state
              176210 state battle unit: character (base) size 1250
                17d280 state
                17d3f0 state
                17d600 state
                17d770 state
                17d8e0 state
                17daf0 state
                17dc60 state
                17ddd0 state
                17df40 state
                17e0b0 state
                17e360 state
                17e580 state
                17e6f0 state
                17ea50 state
                17ed10 state
                17ee80 state
                17f090 state
                17f200 state
                17f370 state
                17f580 state
                17f6f0 state
                17f860 state
                17f9d0 state
                17fb40 state
                17fdf0 state
                180010 state
                180180 state
                1804e0 state
                1807a0 state
                180910 state
                180b20 state
                180c90 state
                180e00 state
                181010 state
                181180 state
                1812f0 state
                181460 state
                1815d0 state
                181880 state
                181aa0 state
                181c10 state
                181f70 state
                182230 state
                1823a0 state
                1825b0 state
                182720 state
                182890 state
                182aa0 state
                182c10 state
                182d80 state
                182ef0 state
                183060 state
                183310 state
                183530 state
                1836a0 state
                183a00 state
          172dd0 state battle attack size 3d0/3e0/3f0
            1721e0 state size 3f0
            172280 state size 3d0
            1726e0 state size 3e0
            172910 state attack in listed parts
              1727e0 state size 9a0
            172c80 state size 400
            173010 state size 3f0
            173cb0 state size 3d0
            173d80 state size 3e0
            173e50 state size 3e0
            173f20 state size 3e0
            173ff0 state size 3e0
            174810 state attack set on its target
              173710 state size 3e0
              1737b0 state size 3e0
              173850 state size 3e0
              1738f0 state size 3e0
              173990 state size 3e0
              173a30 state size 3e0
              173ad0 state size 3e0
              173b70 state size 3e0
              173c10 state size 3e0
              174770 state size 3e0
            174b70 state size 420
            174d80 state size 3f0/400
              187d10 state size 3f0
              188790 state size 3f0
              18aef0 state size 400
              18fe30 state size 400
              194d70 state size 400
            175fe0 state size 3f0/400
              175c70 state size 3f0
              175d20 state size 3f0
              175dd0 state size 400
              175e80 state size 400
              175f30 state size 3f0
            17d1d0 state size 3d0
            17da50 state size 3e0
            17e2c0 state size 3d0
            17e4d0 state size 3e0
            17e9a0 state size 3d0
            17ec60 state size 3d0
            17f4e0 state size 3e0
            17fd50 state size 3d0
            17ff60 state size 3e0
            180430 state size 3d0
            1806f0 state size 3d0
            180f70 state size 3e0
            1817e0 state size 3d0
            1819f0 state size 3e0
            181ec0 state size 3d0
            182180 state size 3d0
            182a00 state size 3e0
            183270 state size 3d0
            183480 state size 3e0
            183950 state size 3d0
            183cf0 state size 3d0
            183f20 state size 3d0
            1845d0 state size 3d0
            184c80 state size 3d0
            184eb0 state size 3d0
            1850d0 state size 410
            185170 state size 3e0
            185390 state size 3d0
            185740 state size 3e0
            186260 state size 3d0
            186490 state size 3e0
            186530 state size 3d0
            1865d0 state size 3d0
            186800 state size 3e0
            186ba0 state size 400
            186c50 state size 3e0
            186e70 state size 3d0
            187390 state size 3f0
            1875c0 state size 3d0
            187c70 state size 3d0
            187f40 state size 3d0
            188160 state size 3e0
            188200 state size 3e0
            1882a0 state size 3d0
            1884c0 state size 3f0
            1886f0 state size 3d0
            188be0 state size 3d0
            189110 state size 3d0
            1891c0 state size 430
            1893e0 state size 3d0
            189a80 state size 3e0
            189ca0 state size 3e0
            18a7f0 state size 3f0
            18a890 state size 3e0
            18a930 state size 3d0
            18b2a0 state size 3d0
            18b4d0 state size 3d0
            18bb80 state size 3d0
            18c230 state size 3d0
            18c460 state size 3d0
            18c680 state size 410
            18c720 state size 3e0
            18c940 state size 3d0
            18ccf0 state size 3e0
            18d810 state size 3d0
            18da40 state size 3e0
            18dde0 state size 400
            18de90 state size 3e0
            18e3b0 state size 3f0
            18e5e0 state size 3d0
            18eb10 state size 3f0
            18ef60 state size 3d0
            18f790 state size 3e0
            1901e0 state size 3d0
            190410 state size 3d0
            190ac0 state size 3d0
            191170 state size 3d0
            1913a0 state size 3d0
            1915c0 state size 410
            191660 state size 3e0
            191880 state size 3d0
            191c30 state size 3e0
            192750 state size 3d0
            192980 state size 3e0
            192d20 state size 400
            192dd0 state size 3e0
            1932f0 state size 3f0
            193520 state size 3d0
            193a50 state size 3f0
            193ea0 state size 3d0
            1946d0 state size 3e0
            194fa0 state size 3d0
            1951d0 state size 3d0
            195700 state size 3d0
            195930 state size 3d0
            195e60 state size 3e0
            1963b0 state size 3d0
            1964b0 state size 3d0
            196550 state size 3e0
            1966e0 state size 3d0
            1967e0 state size 3d0
            1968b0 state size 3d0
            196950 state size 3e0
            196ab0 state size 3d0
            196b50 state size 400
            196c30 state size 3e0
            196d90 state size 3d0
            196ef0 state size 3d0
            196ff0 state size 3d0
            1970f0 state size 3e0
            1972e0 state size 3e0
            1973b0 state size 3e0
            1974b0 state size 3d0
            197550 state size 400
            197660 state size 3d0
            197730 state size 3d0
            197800 state size 3d0
            1978d0 state size 3d0
            197a30 state size 3d0
            197b30 state size 3d0
            197c30 state size 3e0
            197e20 state size 3e0
            197ef0 state size 3e0
            197ff0 state size 3d0
            198090 state size 400
            1981a0 state size 3d0
            198270 state size 3d0
            198340 state size 3d0
            198410 state size 3d0
            198570 state size 3d0
            198670 state size 3d0
            198770 state size 3e0
            198960 state size 3e0
            198a30 state size 3e0
            198b30 state size 3d0
            198bd0 state size 400
            198ce0 state size 3d0
            198db0 state size 3d0
            198e80 state size 3d0
            198f50 state size 3d0
          1745d0 state size b0
        16fc10 state grouped scenery size 640
          1765d0 state
          1766c0 state
          176ec0 state
          176fb0 state
          1777b0 state
          177fb0 state
          1780a0 state
          178f30 state
          179dc0 state
          17ac50 state
          17ad40 state
          17b4f0 state
          17b5e0 state
          17bd90 state
          17be80 state
          17c680 state
          17c770 state
          17cf50 state scenery with glowing parts
          17d040 state
        172e70 state size 410/370
          172d20 state size 380
          17d560 state size 410
          17e860 state size 410
          17eff0 state size 410
          1802f0 state size 410
          180a80 state size 410
          181d80 state size 410
          182510 state size 410
          183810 state size 410
      170a10 state
        172780 state size 60
        1727b0 state size 70
      174180 state battle system +a4 size 1a0
      1748b0 state word over a unit size 50
      174910 ui letter line size 6c
      175270 state size 38
      175320 state size b0
      175340 state battle ground change size 40
      175360 state battle manager +168 size 170
      175380 state battle system +ec size 68
      175500 state size 250
      175530 state battle manager +16c size 160
      175b20 state battle manager +108 size 28
      175b70 state
        175b40 state size 1a0
      175c40 state size 88
    16fa10 state battle ground grid size 10ac
    1709f8 state size 70
    170e50 state size 14
    170e60 state size 14
  170a98 state
    170a88 state
      170a68 state
        170a58 state
      170a78 state
    173490 state
      173380 state
        170c10 state
          170af0 state
            1724b0 state
16eef0
16ef00
16f9d8
16fac4
  1745b4
16fc54
  176614
  176704
  176f04
  176ff4
  1777f4
  177ff4
  1780e4
  178f74
  179e04
  17ac94
  17ad84
  17b534
  17bdd4
  17bec4
  17c7b4
  17cf94
  17d084
16fe00
  170320
  1703b0
    16fd60
      16fe70
  170440
  1704d0
    170200
  170560
    170050
      1700e0
        170170
  1705f0
  170680
  170710
  1707a0
170830
  170880
170840
  1708a0
170850
  1708c0
170860
  16ff10
170870
  16fd50
1709e0
  172db0
170ab0
  1709a0
  1709c0
  170a40
170ad0
  172490
170e40
170f90
  171a90 size 124
    171650 size 3d4
    171760 size 23c
    171870 size 370
    171980 size 370
171ce0
171d74
172828
172f50
  170d14
    170bf4
      1725b4
  170e28
    1726c8
  172af4
    172064
    1721c4
    173214
      173354
  172f00
    172e18
      172228
      1722c8
      172728
      172958
      172cc8
      173058
      173cf8
      173dc8
      173e98
      173f68
      174038
      174858
        173758
        1737f8
        173898
        173938
        1739d8
        173a78
        173b18
        173bb8
        173c58
        1747b8
      174bb8
      174dc8
        187d58
        1887d8
        18af38
        18fe78
        194db8
      176028
        175cb8
        175d68
        175e18
        175ec8
        175f78
      17d218
      17da98
      17e308
      17e518
      17e9e8
      17eca8
      17f528
      17fd98
      17ffa8
      180478
      180738
      180fb8
      181828
      181a38
      181f08
      1821c8
      182a48
      1832b8
      1834c8
      183998
      183d38
      183f68
      184618
      184cc8
      184ef8
      185118
      1851b8
      1853d8
      185788
      1862a8
      1864d8
      186578
      186618
      186848
      186be8
      186c98
      186eb8
      1873d8
      187608
      187cb8
      187f88
      1881a8
      188248
      1882e8
      188508
      188738
      188c28
      189158
      189208
      189428
      189ac8
      189ce8
      18a838
      18a8d8
      18a978
      18b2e8
      18b518
      18bbc8
      18c278
      18c4a8
      18c6c8
      18c768
      18c988
      18cd38
      18d858
      18da88
      18de28
      18ded8
      18e3f8
      18e628
      18eb58
      18efa8
      18f7d8
      190228
      190458
      190b08
      1911b8
      1913e8
      191608
      1916a8
      1918c8
      191c78
      192798
      1929c8
      192d68
      192e18
      193338
      193568
      193a98
      193ee8
      194718
      194fe8
      195218
      195748
      195978
      195ea8
      1963f8
      1964f8
      196598
      196728
      196828
      1968f8
      196998
      196af8
      196b98
      196c78
      196dd8
      196f38
      197038
      197138
      197328
      1973f8
      1974f8
      197598
      1976a8
      197778
      197848
      197918
      197a78
      197b78
      197c78
      197e68
      197f38
      198038
      1980d8
      1981e8
      1982b8
      198388
      198458
      1985b8
      1986b8
      1987b8
      1989a8
      198a78
      198b78
      198c18
      198d28
      198df8
      198ec8
      198f98
    172eb4
      172d64
      17d5a4
      17e8a4
      17f034
      180334
      180ac4
      181dc4
      182554
      183854
  18a474
    18a354
      18a6c4
  18a588
    18a7d8
1730b0
1730c0
175520
1763d8
  1763e8
    176400
      176380 engine battle script size b0
1767a8
  1767b8
    1767c8 size 40
  176ea8
    176c68
      176c48
        176c38
          176c28
      176c58
    176da0
      176c90
        176a00
          1768f0
            1767e0
176c78
1773d8
  1773e8
    177098 size 40
  177798
    177558
      177538
        177528
          177518
      177548
    177690
      177580
        1772d0
          1771c0
            1770b0
177568
177bd8
  177be8
    177898 size 40
  177f98
    177d58
      177d38
        177d28
          177d18
      177d48
    177e90
      177d80
        177ad0
          1779c0
            1778b0
177d68
178198
  1781a8
    178988 size 40
    178cc8 size 50
  178858
    178618
      1785f8
        1785e8
        178e08
          178df8
      178608
    178750
      178640
        1783d0
          1782c0
            1784e0
      178e20
        178bc0
          178ab0
            1789a0
178628
179030
  179040
    179818 size 40
    179b58 size 50
  1796e8
    1794a8
      179488
        179478
        179c98
          179c88
      179498
    1795e0
      1794d0
        179260
          179150
            179370
      179cb0
        179a50
          179940
            179830
1794b8
179eb8
  179ec8
    17a6a8 size 40
    17a9e8 size 50
  17a578
    17a338
      17a318
        17a308
        17ab28
          17ab18
      17a328
    17a470
      17a360
        17a0f0
          179fe0
            17a200
      17ab40
        17a8e0
          17a7d0
            17a6c0
17a348
17b298
17b4d8
  17b4c8
    17b288
      17b268
        17b258
      17b278
    17b3c0
      17b2b0
        17b040
          17af30
            17b150
17b624
17b630
17bb38
17bd78
  17bd68
    17bb28
      17bb08
        17baf8
      17bb18
    17bc60
      17bb50
        17b8e0
          17b7d0
            17b9f0
17bf68
  17bf78
    17bf88 size 40
  17c668
    17c428
      17c408
        17c3f8
          17c3e8
      17c418
    17c560
      17c450
        17c1c0
          17c0b0
            17bfa0
17c438
17c6c4
17c6d0
17c860
  17cd08
    17ccf8
      17ccd8
        17ccc8
          17ccb8
            17cca8
              17cc98
      17cce8
    17ce40
      17cd30
        17ca80
          17cb90
17cd18
17d158
  17d168
    17d180
      17d1a0
        17d130 size 50
17e248
  17e258
    17e270
      17e290
        17e220 size 50
17e928
  17e938
    17e950
      17e900
        17e970 size 50
17ebe8
  17ebf8
    17ec10
      17ec30
        17ebc0 size 50
17fcd8
  17fce8
    17fd00
      17fd20
        17fcb0 size 50
1803b8
  1803c8
    1803e0
      180390
        180400 size 50
180678
  180688
    1806a0
      1806c0
        180650 size 50
181768
  181778
    181790
      1817b0
        181740 size 50
181e48
  181e58
    181e70
      181e20
        181e90 size 50
182108
  182118
    182130
      182150
        1820e0 size 50
1831f8
  183208
    183220
      183240
        1831d0 size 50
1838d8
  1838e8
    183900
      1838b0
        183920 size 50
188b68
  188b78
    188b90
      188bb0
        188b40 size 50
18a200
  18a210
    18a220
      18a1f0
        18a1e0
      18a230
    18ac60
      18ab50
        18a370
          18a250
            18a5c0
18a240
18a5a0
  18a1c0
18eee8
  18eef8
    18ef10
      18ef30
        18eec0 size 50
193e28
  193e38
    193e50
      193e70
        193e00 size 50
159580
  15b000
  15daf0
  16ff20
159630
  15b0a0
  161720
  16ffc0
1596c0
  15b370
  1619f0
  170290
171da0
  171ef0
    171dd0
    171eb0
```
