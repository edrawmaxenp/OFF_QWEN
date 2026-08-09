#!/usr/bin/env python3
"""
Create a PowerPoint presentation on Basic Electronics
"""

from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.enum.text import PP_ALIGN
from pptx.dml.color import RGBColor

def create_basic_electronics_presentation():
    # Create presentation object
    prs = Presentation()
    
    # Set slide dimensions to 16:9 aspect ratio
    prs.slide_width = Inches(13.333)
    prs.slide_height = Inches(7.5)
    
    # Define colors
    title_blue = RGBColor(0, 51, 102)
    accent_orange = RGBColor(255, 102, 0)
    
    def add_title_slide(title, subtitle):
        """Add a title slide"""
        slide_layout = prs.slide_layouts[0]  # Title Slide
        slide = prs.slides.add_slide(slide_layout)
        
        title_shape = slide.shapes.title
        title_shape.text = title
        title_tf = title_shape.text_frame
        title_p = title_tf.paragraphs[0]
        title_p.font.size = Pt(44)
        title_p.font.bold = True
        title_p.font.color.rgb = title_blue
        
        subtitle_shape = slide.placeholders[1]
        subtitle_shape.text = subtitle
        subtitle_tf = subtitle_shape.text_frame
        subtitle_p = subtitle_tf.paragraphs[0]
        subtitle_p.font.size = Pt(24)
        subtitle_p.font.color.rgb = accent_orange
        
        return slide
    
    def add_content_slide(title, content_points):
        """Add a content slide with bullet points"""
        slide_layout = prs.slide_layouts[1]  # Title and Content
        slide = prs.slides.add_slide(slide_layout)
        
        # Set title
        title_shape = slide.shapes.title
        title_shape.text = title
        title_tf = title_shape.text_frame
        title_p = title_tf.paragraphs[0]
        title_p.font.size = Pt(36)
        title_p.font.bold = True
        title_p.font.color.rgb = title_blue
        
        # Set content
        content_shape = slide.placeholders[1]
        content_tf = content_shape.text_frame
        content_tf.clear()
        
        for i, point in enumerate(content_points):
            if i == 0:
                p = content_tf.paragraphs[0]
            else:
                p = content_tf.add_paragraph()
            p.text = point
            p.font.size = Pt(20)
            p.level = 0
            p.space_after = Pt(12)
            
            # Handle sub-bullets (marked with ##)
            if point.startswith("##"):
                p.text = point.replace("##", "")
                p.level = 1
                p.font.size = Pt(18)
        
        return slide
    
    def add_two_column_slide(title, left_title, left_content, right_title, right_content):
        """Add a slide with two columns of content"""
        slide_layout = prs.slide_layouts[1]
        slide = prs.slides.add_slide(slide_layout)
        
        # Set title
        title_shape = slide.shapes.title
        title_shape.text = title
        title_tf = title_shape.text_frame
        title_p = title_tf.paragraphs[0]
        title_p.font.size = Pt(36)
        title_p.font.bold = True
        title_p.font.color.rgb = title_blue
        
        # Remove default content placeholder
        sp = slide.placeholders[1].element
        sp.getparent().remove(sp)
        
        # Create left column
        left_box = slide.shapes.add_textbox(Inches(0.5), Inches(1.5), Inches(6), Inches(5))
        left_tf = left_box.text_frame
        left_tf.clear()
        
        # Left title
        p = left_tf.paragraphs[0]
        p.text = left_title
        p.font.size = Pt(24)
        p.font.bold = True
        p.font.color.rgb = accent_orange
        
        for item in left_content:
            p = left_tf.add_paragraph()
            p.text = item
            p.font.size = Pt(18)
            p.level = 0
            p.space_after = Pt(8)
        
        # Create right column
        right_box = slide.shapes.add_textbox(Inches(7), Inches(1.5), Inches(6), Inches(5))
        right_tf = right_box.text_frame
        right_tf.clear()
        
        # Right title
        p = right_tf.paragraphs[0]
        p.text = right_title
        p.font.size = Pt(24)
        p.font.bold = True
        p.font.color.rgb = accent_orange
        
        for item in right_content:
            p = right_tf.add_paragraph()
            p.text = item
            p.font.size = Pt(18)
            p.level = 0
            p.space_after = Pt(8)
        
        return slide
    
    # ==================== SLIDE 1: Title Slide ====================
    add_title_slide(
        "Basic Electronics",
        "Fundamental Concepts and Components\nIntroduction to Electronic Circuits"
    )
    
    # ==================== SLIDE 2: What is Electronics? ====================
    add_content_slide(
        "What is Electronics?",
        [
            "Study of controlling electrical energy through active and passive components",
            "Deals with the flow of electrons in various devices",
            "Foundation of modern technology and communication systems",
            "Key areas of application:",
            "##Consumer electronics (smartphones, computers)",
            "##Communication systems (radio, television, internet)",
            "##Medical equipment",
            "##Automotive systems",
            "##Industrial automation"
        ]
    )
    
    # ==================== SLIDE 3: Basic Electrical Quantities ====================
    add_two_column_slide(
        "Basic Electrical Quantities",
        "Voltage (V)",
        [
            "Electrical potential difference between two points",
            "Unit: Volts (V)",
            "Symbol: V or E",
            "Analogy: Water pressure in a pipe",
            "Measured with: Voltmeter",
            "Types: DC (constant) and AC (alternating)"
        ],
        "Current (I)",
        [
            "Flow of electric charge through a conductor",
            "Unit: Amperes (A)",
            "Symbol: I",
            "Analogy: Water flow rate in a pipe",
            "Measured with: Ammeter",
            "Direction: Conventional (+ to -) vs Electron flow (- to +)"
        ]
    )
    
    # ==================== SLIDE 4: More Electrical Quantities ====================
    add_two_column_slide(
        "More Electrical Quantities",
        "Resistance (R)",
        [
            "Opposition to current flow",
            "Unit: Ohms (Ω)",
            "Symbol: R",
            "Depends on: material, length, cross-section, temperature",
            "Formula: R = ρL/A",
            "Measured with: Ohmmeter"
        ],
        "Power (P)",
        [
            "Rate of energy transfer in a circuit",
            "Unit: Watts (W)",
            "Symbol: P",
            "Formulas: P = VI = I²R = V²/R",
            "Represents work done per unit time",
            "Important for component ratings"
        ]
    )
    
    # ==================== SLIDE 5: Ohm's Law ====================
    slide = add_content_slide(
        "Ohm's Law",
        [
            "Fundamental relationship in electrical circuits",
            "Discovered by Georg Ohm in 1827",
            "",
            "Formula: V = I × R",
            "",
            "Where:",
            "##V = Voltage (Volts)",
            "##I = Current (Amperes)",
            "##R = Resistance (Ohms)",
            "",
            "Applications:",
            "##Calculate unknown values in circuits",
            "##Design resistor networks",
            "##Troubleshoot electrical problems",
            "",
            "Triangle method: Cover the unknown variable to find the formula"
        ]
    )
    
    # ==================== SLIDE 6: Passive Components ====================
    add_content_slide(
        "Passive Components",
        [
            "Components that cannot amplify or control current",
            "Do not require external power source",
            "",
            "Main Types:",
            "##Resistors - Limit current flow",
            "##Capacitors - Store electrical energy",
            "##Inductors - Store magnetic energy",
            "##Transformers - Change voltage levels",
            "",
            "Characteristics:",
            "##Linear behavior (mostly)",
            "##No power gain",
            "##Bilateral (work in both directions)"
        ]
    )
    
    # ==================== SLIDE 7: Resistors ====================
    slide = add_content_slide(
        "Resistors",
        [
            "Purpose: Oppose or limit current flow",
            "Unit: Ohms (Ω)",
            "",
            "Types:",
            "##Fixed resistors (carbon composition, metal film)",
            "##Variable resistors (potentiometers, rheostats)",
            "##Special types (thermistors, LDRs, varistors)",
            "",
            "Color Code System:",
            "##4-band, 5-band, or 6-band coding",
            "##Colors represent digits, multiplier, and tolerance",
            "",
            "Power Rating: Indicates maximum power dissipation",
            "",
            "Applications: Current limiting, voltage division, biasing"
        ]
    )
    
    # ==================== SLIDE 8: Capacitors ====================
    slide = add_content_slide(
        "Capacitors",
        [
            "Purpose: Store electrical energy in an electric field",
            "Unit: Farads (F) - typically μF, nF, pF",
            "",
            "Structure: Two conductive plates separated by dielectric",
            "",
            "Types:",
            "##Ceramic capacitors",
            "##Electrolytic capacitors (polarized)",
            "##Tantalum capacitors",
            "##Film capacitors",
            "",
            "Key Properties:",
            "##Capacitance: C = Q/V",
            "##Time constant: τ = RC",
            "##Blocks DC, passes AC",
            "",
            "Applications: Filtering, coupling, decoupling, timing circuits"
        ]
    )
    
    # ==================== SLIDE 9: Inductors ====================
    slide = add_content_slide(
        "Inductors",
        [
            "Purpose: Store energy in a magnetic field",
            "Unit: Henrys (H) - typically mH, μH",
            "",
            "Structure: Coil of wire, often with core material",
            "",
            "Types:",
            "##Air core inductors",
            "##Iron core inductors",
            "##Ferrite core inductors",
            "##Toroidal inductors",
            "",
            "Key Properties:",
            "##Inductance depends on turns, core, geometry",
            "##Opposes changes in current",
            "##Time constant: τ = L/R",
            "",
            "Applications: Filtering, transformers, motors, RF circuits"
        ]
    )
    
    # ==================== SLIDE 10: Active Components ====================
    add_content_slide(
        "Active Components",
        [
            "Components that can amplify or control current",
            "Require external power source to operate",
            "",
            "Main Types:",
            "##Diodes - Allow current in one direction",
            "##Transistors - Amplify or switch signals",
            "##Integrated Circuits (ICs) - Complex circuits on chip",
            "##Thyristors - Controlled switches",
            "",
            "Characteristics:",
            "##Can provide power gain",
            "##Non-linear behavior",
            "##Often unidirectional",
            "",
            "Foundation of modern electronics"
        ]
    )
    
    # ==================== SLIDE 11: Diodes ====================
    slide = add_content_slide(
        "Diodes",
        [
            "Semiconductor device allowing current in one direction only",
            "Two terminals: Anode (+) and Cathode (-)",
            "",
            "Types:",
            "##Rectifier diodes - Convert AC to DC",
            "##Zener diodes - Voltage regulation",
            "##LEDs (Light Emitting Diodes) - Light emission",
            "##Schottky diodes - Fast switching",
            "##Photodiodes - Light detection",
            "",
            "Key Parameters:",
            "##Forward voltage drop (0.7V for silicon)",
            "##Maximum reverse voltage",
            "##Maximum forward current",
            "",
            "Applications: Rectification, protection, indication"
        ]
    )
    
    # ==================== SLIDE 12: Transistors ====================
    slide = add_content_slide(
        "Transistors",
        [
            "Three-terminal semiconductor device",
            "Used for amplification and switching",
            "",
            "Main Types:",
            "##BJT (Bipolar Junction Transistor)",
            "###NPN and PNP configurations",
            "###Terminals: Base, Collector, Emitter",
            "##MOSFET (Metal-Oxide-Semiconductor FET)",
            "###N-channel and P-channel",
            "###Terminals: Gate, Drain, Source",
            "",
            "Operating Regions:",
            "##Cutoff (OFF state)",
            "##Active/Linear (Amplification)",
            "##Saturation (ON state)",
            "",
            "Applications: Amplifiers, switches, digital logic"
        ]
    )
    
    # ==================== SLIDE 13: Circuit Configurations ====================
    add_two_column_slide(
        "Circuit Configurations",
        "Series Circuits",
        [
            "Components connected end-to-end",
            "Single path for current flow",
            "",
            "Characteristics:",
            "##Same current through all components",
            "##Voltage divides across components",
            "##Total resistance: R_total = R1 + R2 + ...",
            "##If one component fails, circuit opens",
            "",
            "Example: Christmas lights (old type)"
        ],
        "Parallel Circuits",
        [
            "Components connected across same points",
            "Multiple paths for current flow",
            "",
            "Characteristics:",
            "##Same voltage across all components",
            "##Current divides among branches",
            "##Total resistance: 1/R_total = 1/R1 + 1/R2 + ...",
            "##If one component fails, others continue",
            "",
            "Example: Household wiring"
        ]
    )
    
    # ==================== SLIDE 14: Kirchhoff's Laws ====================
    slide = add_content_slide(
        "Kirchhoff's Laws",
        [
            "Fundamental laws for circuit analysis",
            "",
            "Kirchhoff's Current Law (KCL):",
            "##Sum of currents entering a node = Sum leaving",
            "##Based on conservation of charge",
            "##ΣI_in = ΣI_out",
            "",
            "Kirchhoff's Voltage Law (KVL):",
            "##Sum of voltages around a closed loop = 0",
            "##Based on conservation of energy",
            "##ΣV_rises = ΣV_drops",
            "",
            "Applications:",
            "##Analyze complex circuits",
            "##Verify circuit calculations",
            "##Troubleshoot circuit problems"
        ]
    )
    
    # ==================== SLIDE 15: AC vs DC ====================
    add_two_column_slide(
        "AC vs DC",
        "Direct Current (DC)",
        [
            "Current flows in one direction only",
            "Constant voltage level",
            "",
            "Sources:",
            "##Batteries",
            "##Solar cells",
            "##DC power supplies",
            "",
            "Characteristics:",
            "##Steady polarity",
            "##Frequency = 0 Hz",
            "",
            "Applications: Electronics, batteries, EVs"
        ],
        "Alternating Current (AC)",
        [
            "Current reverses direction periodically",
            "Voltage varies sinusoidally",
            "",
            "Sources:",
            "##Power generators",
            "##Utility grid",
            "##Inverters",
            "",
            "Characteristics:",
            "##Changing polarity",
            "##Frequency: 50/60 Hz",
            "",
            "Applications: Power distribution, motors, appliances"
        ]
    )
    
    # ==================== SLIDE 16: Measurement Tools ====================
    slide = add_content_slide(
        "Measurement Tools",
        [
            "Multimeter:",
            "##Measures voltage, current, resistance",
            "##Digital (DMM) or analog types",
            "##Essential troubleshooting tool",
            "",
            "Oscilloscope:",
            "##Displays voltage vs time waveform",
            "##Analyzes signal characteristics",
            "##Measures frequency, amplitude, phase",
            "",
            "Other Tools:",
            "##LCR meter - Inductance, capacitance, resistance",
            "##Signal generator - Test signal source",
            "##Logic analyzer - Digital signals",
            "",
            "Safety: Always use proper ranges and precautions"
        ]
    )
    
    # ==================== SLIDE 17: Safety in Electronics ====================
    slide = add_content_slide(
        "Safety in Electronics",
        [
            "Electrical Safety:",
            "##Never work on live circuits when possible",
            "##Use insulated tools",
            "##Wear appropriate PPE",
            "##Know emergency procedures",
            "",
            "Component Safety:",
            "##Observe polarity for polarized components",
            "##Don't exceed voltage/current ratings",
            "##Allow capacitors to discharge",
            "##Use heat sinks for power components",
            "",
            "Best Practices:",
            "##Work in dry conditions",
            "##Keep workspace organized",
            "##Use fuses and circuit breakers",
            "##Follow proper grounding practices"
        ]
    )
    
    # ==================== SLIDE 18: Common Applications ====================
    slide = add_content_slide(
        "Common Applications",
        [
            "Power Supplies:",
            "##Convert AC to DC",
            "##Regulate voltage levels",
            "",
            "Amplifiers:",
            "##Audio systems",
            "##Radio frequency",
            "##Sensor signal conditioning",
            "",
            "Digital Circuits:",
            "##Microcontrollers",
            "##Logic gates",
            "##Memory devices",
            "",
            "Sensors & Actuators:",
            "##Temperature, light, pressure sensors",
            "##Motors, relays, displays",
            "",
            "Communication Systems:",
            "##Radio, WiFi, Bluetooth"
        ]
    )
    
    # ==================== SLIDE 19: Summary ====================
    slide = add_content_slide(
        "Summary",
        [
            "Electronics fundamentals are essential for understanding modern technology",
            "",
            "Key Concepts Covered:",
            "##Voltage, current, resistance, and power relationships",
            "##Ohm's Law and Kirchhoff's Laws",
            "##Passive components: Resistors, capacitors, inductors",
            "##Active components: Diodes, transistors",
            "##Series and parallel circuit configurations",
            "##AC vs DC characteristics",
            "",
            "Next Steps:",
            "##Practice circuit analysis",
            "##Build simple circuits",
            "##Learn circuit simulation software",
            "##Explore specific applications"
        ]
    )
    
    # ==================== SLIDE 20: Q&A ====================
    add_title_slide(
        "Questions & Answers",
        "Thank You!\n\nContact: electronics@example.com"
    )
    
    # Save the presentation
    output_file = "/workspace/Basic_Electronics_Presentation.pptx"
    prs.save(output_file)
    
    print(f"Presentation created successfully: {output_file}")
    print(f"Total slides: {len(prs.slides)}")
    
    return output_file

if __name__ == "__main__":
    create_basic_electronics_presentation()
