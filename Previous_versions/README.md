# Previous versions of the board

[← Back to the main page](../README.md)

These boards are kept for reference and are **no longer developed**. For a new build use **[V2_Rev2.0](../README.md#the-board-v2_rev20)**.

| Version | Atom supply | LIN transceiver | Archive |
| ------- | ----------- | --------------- | ------- |
| V1_Rev2.5 | 3.3V | TJA1028 | [Fuji_HK_V1_R2.5.zip](Fuji_HK_V1_R2.5.zip) |
| V2_Rev1.5 | 5V | MCP2025 (EOL) | [Fuji_HK_V2_R1.5.zip](Fuji_HK_V2_R1.5.zip) |
| V1_Rev2.0 | 3.3V | MCP2025 (EOL) | [Fuji_HK_V1_R2.0.zip](Fuji_HK_V1_R2.0.zip) |
| [First prototype](#the-first-prototype) (2022) | 3.3V | MCP2025 (EOL), DIP-8 | [Fuji_HK_1st_ONE.zip](Fuji_HK_1st_ONE.zip) |

* The [included firmware](../Firmware/README.md) is tested on a real unit with the **first prototype**.
* **V2_Rev1.5** was tested by other users; the firmware version they used is not known.
* The **V1_Rev2.5** archive also contains the schematic in PDF, the BOM, the pick and place file, a STEP model and,
in the `JLCPCB` folder, the BOM and placement (CPL) files ready for JLCPCB's SMT assembly service.
* When the JLCPCB site prompts you to upload Gerber files, directly upload the archive you have chosen (not valid for the first prototype, see [below](#the-first-prototype)).

> ⚠️ ***These boards have no reverse polarity protection: swapping 12V and GND can fry the PCB. Check the [wiring](../README.md#wiring) before powering on.***

The [connection](../README.md#connection) and the [assembly](../README.md#assembly) are the same as V2_Rev2.0, except for the first prototype, which uses through-hole parts.

## Schematic

V1_Rev2.0 and V2_Rev1.5 (click to enlarge). The V1_Rev2.5 schematic is in the PDF included in its archive.

<a href="https://user-images.githubusercontent.com/80490825/233783775-efdf0b0c-d2d9-4551-94d4-81a8f3df71db.jpg"><img src="https://user-images.githubusercontent.com/80490825/233783775-efdf0b0c-d2d9-4551-94d4-81a8f3df71db.jpg" alt="Schematic of the previous versions" width="450"></a>

## Bill of Materials

**🚫 Be careful, the two ICs cannot be replaced because of different pins layout: IC1 and U1 on V1_Rev2.0 / V2_Rev1.5, U1 and U2 on V1_Rev2.5 🚫**

<details>
<summary><b>V1_Rev2.5</b></summary>

| Manufacturer Code | Description | Designator | LCSC | Notes | Replaceable |
| ----------------- | ----------- | ---------- | ---- | ----- | ----------- |
| TJA1028TK/3V3/20/J | LIN transceiver with 3.3V regulator, HVSON8 | U2 | C3229276 | Replaces the MCP2025 (EOL) | N |
| TPS82140SILR | DC DC converter module 0.9-6V 2A | U1 | C544385 | | N |
| C2012X5R1C106M125AC | Capacitor 10UF 16V X5R 0805 | C1, C3 | C95841 | | Y |
| 0805YD226MAT2A | Capacitor 22UF 16V X5R 0805 | C2 | C3039691 | | Y |
| CPF0805B133KE | Resistor SMD 133K OHM 0.1% 0805 | R1 | C723662 | Output voltage divider | Y |
| CPF0805B42K2E1 | Resistor SMD 42.2K OHM 0.1% 0805 | R2 | | Output voltage divider (3.3V) | Y |
| CPF0805B10K7E1 | Resistor SMD 10.7K OHM 0.1% 0805 | R3 | C110775 | | Y |
| 0805W8F6801T5E | Resistor SMD 6.8K OHM 1% 125mW 0805 | R4 | C17772 | Power good LED / PG pull-up, keep it ≥ 6 kΩ (see the [note on R4](../README.md#bill-of-materials)) | Y |
| 150080VS75000 | LED GREEN CLEAR 0805 SMD | L1 | | | Y |
| TSM-105-01-F-SV | Connector HEADER SMD 5POS 2.54MM | J1 | C2883762 | | Y |
| TSM-104-01-F-SV | Connector HEADER SMD 4POS 2.54MM | J2 | C2883761 | | Y |
| S3B-ZR-SM4A-TF(LF)(SN) | Connector HEADER SMD R/A 3POS 1.5MM | J3 | C72591 | | Y |

</details>

<details>
<summary><b>V1_Rev2.0 and V2_Rev1.5</b></summary>

| Manufacturer Code | Description | Designer | Notes | Replaceable |
| ----------------- | ----------- | -------- | ----- | ----------- |
| MCP2025-330E/MD | IC TRANSCEIVER HALF 1/1 8DFN | IC1 | For both designs | N |
| ^ this part is EOL and hard to find. The best drop in replacement seems to be the TJA1028TK/3V3J, but I've not tried it yet | IC TRANSCEIVER HVSON8 | IC1 | For 3.3V | N |
| TPS82140SILR | DC DC CONVERTER 0.9-6V | U1 | For both designs | N |
| C2012X5R1C106M085AC | Capacitor 10UF 16V X5R 0805 | C1 | For both designs | Y |
| CL21A226MOQNNNE | Capacitor 22UF 16V X5R 0805 | C2 | For both designs | Y |
| C2012X5R1C106M085AC | Capacitor 10UF 16V X5R 0805 | C3 | For both designs | Y |
| RP73PF2A133KBTDF | Resistor SMD 133K OHM 0.1% 1/4W 0805 | R1 | For both designs | Y |
| **CPF0805B42K2E1** | Resistor SMD 42.2K OHM 0.1% 1/10W 0805 | **R2** | Only for "V1_ Rev2.0" design (sets up the DC/DC converter to 3.3V) | Y |
| **RP73PF2A24K9BTDF** | Resistor SMD 24.9K OHM 0.1% 1/4W 0805 | **R2** | Only for "V2_ Rev1.5" design (sets up the DC/DC converter to 5V) | Y |
| CRT0805-BY-1002ELF | Resistor SMD 10K OHM 0.1% 1/8W 0805 | R3 | For both designs | Y |
| ERA-6AED122V | Resistor SMD 1.2K OHM 0.5% 1/8W 0805 | R4 | For both designs. With 1.2 kΩ the PG pin sinks 10 mA when low (absolute maximum): a 6.8 kΩ resistor is recommended, see the [note on R4](../README.md#bill-of-materials) | Y |
| 150080VS75000 | LED GREEN CLEAR 0805 SMD | L1 | For both designs | Y |
| TSM-105-01-F-SV | Connector HEADER SMD 5POS 2.54MM | J1 | For both designs | Y |
| TSM-104-01-F-SV | Connector HEADER SMD 4POS 2.54MM | J2 | For both designs | Y |
| S3B-ZR-SM4A-TF(LF)(SN) | Connector HEADER SMD R/A 3POS 1.5MM | J3 | For both designs | Y |

</details>

## The first prototype

This is the very first version of the board, the one I shared on the
[Home Assistant Community](https://community.home-assistant.io/t/fujitsu-ac-heat-pump-integration-via-esphome-esp32/407610/80?u=fosv).
It shows where the project started, and it is still the board used to test the firmware on a real unit.

* Through-hole board: MCP2025 in DIP-8 package and pin headers. Only R1 and C1 are SMD (0805)
* The 3.3V supply comes from an **external 12V to 3.3V buck module** with 4 pins (SHDN, VIN, GND, VOUT), plugged into J2
* The order of the pins on the 3-Wires connector is the same as all the other boards: pin 1 = GND, pin 2 = LIN, pin 3 = 12V

<a href="../docs/images/Fuji_HK_1st_ONE_schematic.png"><img src="../docs/images/Fuji_HK_1st_ONE_schematic.png" alt="Schematic of the first prototype" width="450"></a>

| Component | Description | Designator |
| --------- | ----------- | ---------- |
| MCP2025-330E/P | LIN transceiver with 3.3V regulator, DIP-8 (EOL) | IC1 |
| Buck module | 12V to 3.3V, 4 pins | J2 |
| RT0805BRD0710KL | Resistor SMD 10K OHM 0805 | R1 |
| C0805C106K3PACTU | Capacitor 10UF 0805 | C1 |
| TSW-104-07-G-S-LL | Pin header 4POS 2.54MM | J1 |
| TSW-105-07-G-S-LL | Pin header 5POS 2.54MM | J3 |
| S3B-ZR(LF)(SN) | JST ZR connector 3POS 1.5MM | J4 |

The archive contains the Altium sources, schematic and assembly drawings in PDF, BOM, STEP model, Gerber and drill files.
To order it, upload only the content of `Project Outputs for Fuji_HK/Fabrication/Gerber` and `Project Outputs for Fuji_HK/Fabrication/NC Drill`:
the board outline is in the `.GM1` file.
