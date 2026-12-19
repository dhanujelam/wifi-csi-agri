import os
import subprocess
from pptx import Presentation
from pptx.util import Inches, Pt
from pptx.enum.text import PP_ALIGN
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE

# ─── Dimensions (16:9 Widescreen) ──────────────────────────────
SLIDE_W = Inches(13.333)
SLIDE_H = Inches(7.5)

prs = Presentation()
prs.slide_width = SLIDE_W
prs.slide_height = SLIDE_H
blank_layout = prs.slide_layouts[6]

# ─── Color Palette ─────────────────────────────────────────────
BG_COLOR       = RGBColor(11, 15, 25)     # #0B0F19 Deep Night Slate
CARD_BG        = RGBColor(21, 30, 51)     # #151E33 Panel Card
CARD_BORDER    = RGBColor(34, 48, 85)     # #223055 Border
LIME_YELLOW    = RGBColor(226, 249, 82)   # #E2F952 Primary Headline
NEON_CYAN      = RGBColor(0, 229, 255)    # #00E5FF Accent Cyan
SIGNAL_GREEN   = RGBColor(16, 185, 129)   # #10B981 Emerald
AMBER_ORANGE   = RGBColor(245, 158, 11)   # #F59E0B Warning
ALERT_RED      = RGBColor(239, 68, 68)    # #EF4444 Alert
TEXT_WHITE     = RGBColor(255, 255, 255)
TEXT_MUTED     = RGBColor(148, 163, 184)  # #94A3B8 Secondary
TEXT_DIM       = RGBColor(100, 116, 139)  # #64748B

def set_slide_background(slide):
    bg_shape = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, 0, 0, SLIDE_W, SLIDE_H)
    bg_shape.fill.solid()
    bg_shape.fill.fore_color.rgb = BG_COLOR
    bg_shape.line.fill.background()
    return bg_shape

def add_header(slide, title_text, category_text="K! HACKS 4.0 | CEG TECH FORUM"):
    # Header tag
    cat_box = slide.shapes.add_textbox(Inches(0.8), Inches(0.4), Inches(8), Inches(0.3))
    tf = cat_box.text_frame
    tf.word_wrap = True
    p = tf.paragraphs[0]
    p.text = category_text.upper()
    p.font.size = Pt(11)
    p.font.bold = True
    p.font.color.rgb = NEON_CYAN

    # Main Title
    title_box = slide.shapes.add_textbox(Inches(0.8), Inches(0.65), Inches(11.7), Inches(0.8))
    tf = title_box.text_frame
    tf.word_wrap = True
    p = tf.paragraphs[0]
    p.text = title_text
    p.font.size = Pt(26)
    p.font.bold = True
    p.font.color.rgb = LIME_YELLOW

    # Top right event branding
    ev_box = slide.shapes.add_textbox(Inches(9.5), Inches(0.4), Inches(3.0), Inches(0.5))
    tf = ev_box.text_frame
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.RIGHT
    p.text = "K! HACKS 4.0"
    p.font.size = Pt(16)
    p.font.bold = True
    p.font.color.rgb = TEXT_WHITE

def add_footer(slide):
    line = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(0.8), Inches(6.9), Inches(11.733), Inches(0.02))
    line.fill.solid()
    line.fill.fore_color.rgb = CARD_BORDER
    line.line.fill.background()

    f_box = slide.shapes.add_textbox(Inches(0.8), Inches(6.95), Inches(7), Inches(0.4))
    tf = f_box.text_frame
    p = tf.paragraphs[0]
    p.text = "College of Engineering Guindy | Anna University, Chennai — CEG Tech Forum"
    p.font.size = Pt(9)
    p.font.color.rgb = TEXT_DIM

    f_box2 = slide.shapes.add_textbox(Inches(8.5), Inches(6.95), Inches(4), Inches(0.4))
    tf = f_box2.text_frame
    p = tf.paragraphs[0]
    p.alignment = PP_ALIGN.RIGHT
    p.text = "Wi-Fi CSI Perimeter Intrusion Detection"
    p.font.size = Pt(9)
    p.font.color.rgb = TEXT_MUTED

# ─── SLIDE 1: TITLE SLIDE ──────────────────────────────────────
s1 = prs.slides.add_slide(blank_layout)
set_slide_background(s1)

# Central Accent Box
c_box = s1.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(1.5), Inches(1.4), Inches(10.333), Inches(4.7))
c_box.fill.solid()
c_box.fill.fore_color.rgb = CARD_BG
c_box.line.color.rgb = CARD_BORDER
c_box.line.width = Pt(1.5)

tb = s1.shapes.add_textbox(Inches(2.0), Inches(1.8), Inches(9.333), Inches(3.8))
tf = tb.text_frame
tf.word_wrap = True

p0 = tf.paragraphs[0]
p0.text = "K! HACKS 4.0 — CEG TECH FORUM"
p0.font.size = Pt(14)
p0.font.bold = True
p0.font.color.rgb = NEON_CYAN
p0.space_after = Pt(14)

p1 = tf.add_paragraph()
p1.text = "Wi-Fi CSI Perimeter Radar"
p1.font.size = Pt(36)
p1.font.bold = True
p1.font.color.rgb = LIME_YELLOW
p1.space_after = Pt(10)

p2 = tf.add_paragraph()
p2.text = "Device-Free, Offline RF Tripwire for Human-Elephant Conflict Mitigation"
p2.font.size = Pt(18)
p2.font.color.rgb = TEXT_WHITE
p2.space_after = Pt(20)

p3 = tf.add_paragraph()
p3.text = "Securing agricultural borders and forest boundaries without cameras, fences, or cloud dependency using 2.4 GHz physical-layer radio wave deformation."
p3.font.size = Pt(13)
p3.font.color.rgb = TEXT_MUTED

add_footer(s1)

# ─── SLIDE 2: PROBLEM STATEMENT ────────────────────────────────
s2 = prs.slides.add_slide(blank_layout)
set_slide_background(s2)
add_header(s2, "PROBLEM STATEMENT & LIMITATIONS", "BACKGROUND & CONTEXT")

cards_data_s2 = [
    ("Optical & CCTV Cameras", "Fail in dense darkness, rain, fog, and thick canopy. High power consumption; creates blind spots.", AMBER_ORANGE),
    ("Electric Fencing", "Lethal danger to humans & wildlife. Frequent line cutting, high capital expenditure, and regular maintenance.", ALERT_RED),
    ("PIR Infrared Sensors", "Excessive false positives from thermal drift, solar heat, swaying trees, and harmless small animals.", AMBER_ORANGE),
    ("GPS & Radio Collars", "Invasive capture required; tracks only tagged herd leaders; leaves untagged solitary bulls undetected.", CARD_BORDER)
]

for idx, (title, desc, col) in enumerate(cards_data_s2):
    x = Inches(0.8 + idx * 2.98)
    card = s2.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, x, Inches(1.7), Inches(2.8), Inches(4.8))
    card.fill.solid()
    card.fill.fore_color.rgb = CARD_BG
    card.line.color.rgb = col
    card.line.width = Pt(1.5)

    tb = s2.shapes.add_textbox(x + Inches(0.2), Inches(1.9), Inches(2.4), Inches(4.3))
    tf = tb.text_frame
    tf.word_wrap = True
    p = tf.paragraphs[0]
    p.text = f"LIMITATION {idx+1}"
    p.font.size = Pt(11)
    p.font.bold = True
    p.font.color.rgb = col
    p.space_after = Pt(8)

    p2 = tf.add_paragraph()
    p2.text = title
    p2.font.size = Pt(18)
    p2.font.bold = True
    p2.font.color.rgb = TEXT_WHITE
    p2.space_after = Pt(14)

    p3 = tf.add_paragraph()
    p3.text = desc
    p3.font.size = Pt(13)
    p3.font.color.rgb = TEXT_MUTED

add_footer(s2)

# ─── SLIDE 3: SOLUTION ABSTRACT ────────────────────────────────
s3 = prs.slides.add_slide(blank_layout)
set_slide_background(s3)
add_header(s3, "SOLUTION ABSTRACT: INVISIBLE RF TRIPWIRE", "PROPOSED INNOVATION")

# Left Column: Abstract narrative
left_card = s3.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(0.8), Inches(1.7), Inches(6.0), Inches(4.8))
left_card.fill.solid()
left_card.fill.fore_color.rgb = CARD_BG
left_card.line.color.rgb = CARD_BORDER

tb_l = s3.shapes.add_textbox(Inches(1.1), Inches(1.9), Inches(5.4), Inches(4.4))
tf_l = tb_l.text_frame
tf_l.word_wrap = True
p = tf_l.paragraphs[0]
p.text = "CORE PARADIGM SHIFT"
p.font.size = Pt(11)
p.font.bold = True
p.font.color.rgb = NEON_CYAN
p.space_after = Pt(10)

p2 = tf_l.add_paragraph()
p2.text = "Device-Free Physical Layer Sensing"
p2.font.size = Pt(22)
p2.font.bold = True
p2.font.color.rgb = TEXT_WHITE
p2.space_after = Pt(12)

abstract_points = [
    "• Uses commodity 2.4 GHz ESP32 transceivers to establish an invisible multi-beam microwave tripwire across forest fringes.",
    "• Rather than treating Wi-Fi as an on/off broken link, the receiver inspects the Channel State Information (CSI) across 52 OFDM subcarriers.",
    "• Biological tissue acts as a dielectric absorber; changes in reflection and phase fingerprints identify movement.",
    "• Evaluates spatial multi-corridor correlation: differentiates a single human crossing from a multi-ton elephant herd."
]
for pt in abstract_points:
    p_item = tf_l.add_paragraph()
    p_item.text = pt
    p_item.font.size = Pt(12)
    p_item.font.color.rgb = TEXT_MUTED
    p_item.space_after = Pt(6)

# Right Column: 3 Pillars
pillars = [
    ("52 OFDM Subcarriers", "Analyzes physical multipath amplitude across 52 discrete frequency channels for fine spatial resolution.", NEON_CYAN),
    ("Multi-Corridor Spatial Fusion", "Three battery nodes create overlapping Fresnel zones. Spatial voting eliminates false single-link alarms.", SIGNAL_GREEN),
    ("100% Edge Autonomy", "Runs offline on ESP32 microcontrollers. Zero cloud reliance, zero external routers, <0.5W total power.", LIME_YELLOW)
]
for idx, (p_title, p_desc, p_col) in enumerate(pillars):
    y = Inches(1.7 + idx * 1.65)
    p_card = s3.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(7.1), y, Inches(5.4), Inches(1.45))
    p_card.fill.solid()
    p_card.fill.fore_color.rgb = CARD_BG
    p_card.line.color.rgb = p_col

    tb_r = s3.shapes.add_textbox(Inches(7.3), y + Inches(0.15), Inches(5.0), Inches(1.15))
    tf_r = tb_r.text_frame
    tf_r.word_wrap = True
    p_t = tf_r.paragraphs[0]
    p_t.text = p_title
    p_t.font.size = Pt(15)
    p_t.font.bold = True
    p_t.font.color.rgb = p_col
    p_t.space_after = Pt(4)

    p_d = tf_r.add_paragraph()
    p_d.text = p_desc
    p_d.font.size = Pt(11)
    p_d.font.color.rgb = TEXT_MUTED

add_footer(s3)

# ─── SLIDE 4: ARCHITECTURE AND SYSTEM DESIGN ───────────────────
s4 = prs.slides.add_slide(blank_layout)
set_slide_background(s4)
add_header(s4, "ARCHITECTURE & SYSTEM DESIGN", "HARDWARE & NETWORK TOPOLOGY")

# Left Column: Deployment Diagram
diag_card = s4.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(0.8), Inches(1.7), Inches(5.7), Inches(4.8))
diag_card.fill.solid()
diag_card.fill.fore_color.rgb = CARD_BG
diag_card.line.color.rgb = CARD_BORDER

tb_d = s4.shapes.add_textbox(Inches(1.0), Inches(1.9), Inches(5.3), Inches(4.4))
tf_d = tb_d.text_frame
tf_d.word_wrap = True

p_dt = tf_d.paragraphs[0]
p_dt.text = "PHYSICAL DEPLOYMENT TOPOLOGY"
p_dt.font.size = Pt(12)
p_dt.font.bold = True
p_dt.font.color.rgb = NEON_CYAN
p_dt.space_after = Pt(12)

d_points = [
    "• Transmitters (TX1, TX2, TX3): Arranged in a vertical line with 0.5m spacing on forest boundaries.",
    "• Sensing Gap: 1.5m to 2.5m corridor between TX array and the RX Hub.",
    "• Fresnel Zone Radius: r1 = 0.25m at 2.4 GHz; overlapping beams create continuous detection coverage.",
    "• Elevation: Mounted 0.5m above ground to clear ground bounce multipath reflection.",
    "• Independent Power: Each TX node operates autonomously on an independent LiPo battery unit."
]
for pt in d_points:
    p_item = tf_d.add_paragraph()
    p_item.text = pt
    p_item.font.size = Pt(12)
    p_item.font.color.rgb = TEXT_MUTED
    p_item.space_after = Pt(8)

# Right Column: Protocol & Receiver Hub
specs = [
    ("ESP-NOW Protocol", "Connectionless, low-latency 802.11 action frames directly between nodes. No pairing, no router, no IP stack overhead."),
    ("Forced 802.11g 24M OFDM", "Forces radio PHY into OFDM transmission mode, generating hardware CSI subcarrier matrix for every packet."),
    ("Prime-Staggered Intervals", "TX1 (40ms), TX2 (43ms), TX3 (47ms) -> ~70 frames/sec total without collision or contention."),
    ("Receiver Hub (RX Node 2)", "Features 1.8\" ST7735 color display, RGB LED, tactile zero-noise button, and USB telemetry link.")
]
for idx, (s_title, s_desc) in enumerate(specs):
    y = Inches(1.7 + idx * 1.22)
    card_s = s4.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(6.8), y, Inches(5.7), Inches(1.1))
    card_s.fill.solid()
    card_s.fill.fore_color.rgb = CARD_BG
    card_s.line.color.rgb = CARD_BORDER

    tb_s = s4.shapes.add_textbox(Inches(7.0), y + Inches(0.1), Inches(5.3), Inches(0.9))
    tf_s = tb_s.text_frame
    tf_s.word_wrap = True
    p_st = tf_s.paragraphs[0]
    p_st.text = s_title
    p_st.font.size = Pt(13)
    p_st.font.bold = True
    p_st.font.color.rgb = SIGNAL_GREEN
    p_st.space_after = Pt(2)

    p_sd = tf_s.add_paragraph()
    p_sd.text = s_desc
    p_sd.font.size = Pt(11)
    p_sd.font.color.rgb = TEXT_MUTED

add_footer(s4)

# ─── SLIDE 5: SIGNAL PROCESSING PIPELINE ───────────────────────
s5 = prs.slides.add_slide(blank_layout)
set_slide_background(s5)
add_header(s5, "10-STAGE REAL-TIME DSP PIPELINE", "EDGE COMPUTING ON ESP32")

dsp_stages = [
    ("1. Packet Ingestion", "MAC validation & 128-byte raw buffer check"),
    ("2. Amplitude Extr.", "A[k] = sqrt(re² + im²) across 64 subcarriers"),
    ("3. Bin Pruning", "Extracts 52 data bins; drops DC and guard bands"),
    ("4. L2 Normalization", "Â[k] = 100 * A[k] / ||A||₂ cancels AGC jumps"),
    ("5. Spectral Distance", "Distortion D = (1/52) * Σ |Â[k] - Baseline[k]|"),
    ("6. Glitch Filtering", "Median-5 filter + Exponential Moving Average"),
    ("7. Z-Score Metric", "z = (D̃ - μ) / σ against calibrated statistics"),
    ("8. RSSI Drop Cue", "dropDb = max(0, Base_RSSI - RSSI_ema)"),
    ("9. Motion Variance", "Rolling variance over 25 samples for stealth moves"),
    ("10. Common-Mode Rej.", "z_adj = z - 0.70 * z_min rejects wind/tree sway")
]

for idx, (st_name, st_desc) in enumerate(dsp_stages):
    col = idx % 5
    row = idx // 5
    x = Inches(0.8 + col * 2.38)
    y = Inches(1.7 + row * 2.5)

    card = s5.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, x, y, Inches(2.25), Inches(2.2))
    card.fill.solid()
    card.fill.fore_color.rgb = CARD_BG
    card.line.color.rgb = NEON_CYAN if idx in [3, 6, 9] else CARD_BORDER
    card.line.width = Pt(1.5) if idx in [3, 6, 9] else Pt(1.0)

    tb = s5.shapes.add_textbox(x + Inches(0.1), y + Inches(0.15), Inches(2.05), Inches(1.9))
    tf = tb.text_frame
    tf.word_wrap = True
    p = tf.paragraphs[0]
    p.text = f"STAGE {idx+1}"
    p.font.size = Pt(10)
    p.font.bold = True
    p.font.color.rgb = LIME_YELLOW
    p.space_after = Pt(4)

    p2 = tf.add_paragraph()
    p2.text = st_name
    p2.font.size = Pt(13)
    p2.font.bold = True
    p2.font.color.rgb = TEXT_WHITE
    p2.space_after = Pt(6)

    p3 = tf.add_paragraph()
    p3.text = st_desc
    p3.font.size = Pt(10)
    p3.font.color.rgb = TEXT_MUTED

add_footer(s5)

# ─── SLIDE 6: TARGET CLASSIFICATION LOGIC ──────────────────────
s6 = prs.slides.add_slide(blank_layout)
set_slide_background(s6)
add_header(s6, "TARGET CLASSIFICATION & DECISION LOGIC", "HUMAN VS. ELEPHANT SEPARATION")

targets = [
    ("SMALL PERTURBATION", "< 35% Threat Index", "1 Beam Occlusion", "Hand wave, foliage sway, or small birds crossing. Ignored by alarm engine to prevent habituation.", SIGNAL_GREEN),
    ("HUMAN CROSSING", "35% - 69% Threat Index", "1 to 2 Beams Disturbed", "Single human crossing perimeter corridor. System marks WATCH / HUMAN INTRUSION on display.", AMBER_ORANGE),
    ("ELEPHANT HERD", "≥ 70% Threat Index", "ALL 3 Beams Shadowed", "Massive 4-ton dielectric body blocks all 3 RF Fresnel zones simultaneously. Triggers siren & strobe.", ALERT_RED)
]

for idx, (t_name, t_score, t_beam, t_desc, t_col) in enumerate(targets):
    x = Inches(0.8 + idx * 3.98)
    card = s6.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, x, Inches(1.7), Inches(3.78), Inches(4.8))
    card.fill.solid()
    card.fill.fore_color.rgb = CARD_BG
    card.line.color.rgb = t_col
    card.line.width = Pt(2.0)

    tb = s6.shapes.add_textbox(x + Inches(0.25), Inches(1.95), Inches(3.28), Inches(4.3))
    tf = tb.text_frame
    tf.word_wrap = True

    p = tf.paragraphs[0]
    p.text = t_name
    p.font.size = Pt(18)
    p.font.bold = True
    p.font.color.rgb = t_col
    p.space_after = Pt(6)

    p2 = tf.add_paragraph()
    p2.text = t_score
    p2.font.size = Pt(14)
    p2.font.bold = True
    p2.font.color.rgb = TEXT_WHITE
    p2.space_after = Pt(4)

    p3 = tf.add_paragraph()
    p3.text = f"Spatial Impact: {t_beam}"
    p3.font.size = Pt(12)
    p3.font.bold = True
    p3.font.color.rgb = NEON_CYAN
    p3.space_after = Pt(12)

    p4 = tf.add_paragraph()
    p4.text = t_desc
    p4.font.size = Pt(12)
    p4.font.color.rgb = TEXT_MUTED

add_footer(s6)

# ─── SLIDE 7: FEASIBILITY AND UNIQUE SELLING POINTS ────────────
# EXACT REPLICA OF THE USER'S PHOTO SLIDE
s7 = prs.slides.add_slide(blank_layout)
set_slide_background(s7)

# Title styled exactly as user slide
title_box = s7.shapes.add_textbox(Inches(0.8), Inches(0.5), Inches(10.5), Inches(0.9))
tf = title_box.text_frame
tf.word_wrap = True
p = tf.paragraphs[0]
p.text = "FEASIBILITY AND UNIQUE SELLING POINTS"
p.font.size = Pt(28)
p.font.bold = True
p.font.color.rgb = LIME_YELLOW

ev_box = s7.shapes.add_textbox(Inches(9.5), Inches(0.5), Inches(3.0), Inches(0.6))
tf = ev_box.text_frame
p = tf.paragraphs[0]
p.alignment = PP_ALIGN.RIGHT
p.text = "K! HACKS 4.0"
p.font.size = Pt(18)
p.font.bold = True
p.font.color.rgb = TEXT_WHITE

# 6 Cards Grid (2 rows x 3 cols)
cards_data = [
    ("📷", "No camera", "Works in the dark, with no privacy issue and no image data.", AMBER_ORANGE),
    ("🔌", "100% offline", "The decision is made on the node. No SIM or internet needed.", NEON_CYAN),
    ("🔔", "Zone-specific response", "Only the nearest unit fires, so animals get used to it less.", TEXT_WHITE),
    ("📚", "Size-class detection", "Separates large animals from boar and humans before acting.", NEON_CYAN),
    ("₹", "Low cost, compact", "ESP32-class nodes, not cameras or kilometres of fence.", AMBER_ORANGE),
    ("☀️", "Solar and low power", "Battery nodes that sleep and wake, for remote forest edges.", SIGNAL_GREEN)
]

for idx, (icon, heading, detail, icon_col) in enumerate(cards_data):
    col = idx % 3
    row = idx // 3
    x = Inches(0.8 + col * 3.98)
    y = Inches(1.6 + row * 2.5)

    # Card background
    card = s7.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, x, y, Inches(3.78), Inches(2.3))
    card.fill.solid()
    card.fill.fore_color.rgb = CARD_BG
    card.line.color.rgb = CARD_BORDER
    card.line.width = Pt(1.0)

    # Circular icon badge
    circle = s7.shapes.add_shape(MSO_SHAPE.OVAL, x + Inches(0.25), y + Inches(0.25), Inches(0.7), Inches(0.7))
    circle.fill.solid()
    circle.fill.fore_color.rgb = icon_col
    circle.line.fill.background()

    # Icon emoji text
    tf_c = circle.text_frame
    p_c = tf_c.paragraphs[0]
    p_c.alignment = PP_ALIGN.CENTER
    p_c.text = icon
    p_c.font.size = Pt(16)
    p_c.font.color.rgb = RGBColor(0, 0, 0) if icon_col in [LIME_YELLOW, AMBER_ORANGE, NEON_CYAN] else TEXT_WHITE

    # Text box
    tb = s7.shapes.add_textbox(x + Inches(0.25), y + Inches(1.05), Inches(3.28), Inches(1.15))
    tf = tb.text_frame
    tf.word_wrap = True

    p1 = tf.paragraphs[0]
    p1.text = heading
    p1.font.size = Pt(16)
    p1.font.bold = True
    p1.font.color.rgb = TEXT_WHITE
    p1.space_after = Pt(4)

    p2 = tf.add_paragraph()
    p2.text = detail
    p2.font.size = Pt(11)
    p2.font.color.rgb = TEXT_MUTED

add_footer(s7)

# ─── SLIDE 8: HARDWARE IMPLEMENTATION ──────────────────────────
s8 = prs.slides.add_slide(blank_layout)
set_slide_background(s8)
add_header(s8, "PHYSICAL PROTOTYPE IMPLEMENTATION", "EXPERIMENTAL SETUP")

hw_components = [
    ("Transmitter Units (x3)", "Standalone ESP32 boards equipped with 1000mAh LiPo cells, 5V boost converters, and rocker power switches. Overhung antenna orientation ensures clean 2.4 GHz ground plane clearance.", LIME_YELLOW),
    ("Receiver Hub (RX Node)", "Classic ESP32 connected to 1.8\" ST7735 160x128 color TFT, HW-478 RGB LED module, and tactile page/tare buttons. Renders real-time 6-page dashboard at 10 Hz refresh rate.", NEON_CYAN),
    ("Instant Noise Zeroing", "Tactile Red Button tap snapshots ambient RF multipath reflections in 1 millisecond. Re-indexes clean baseline on the fly, eliminating false triggers from fans or shifting weather.", SIGNAL_GREEN),
    ("Multi-Tier Audio Alert", "Streams real-time serial telemetry to laptop command station. Automatically triggers custom high-decibel siren strictly for Elephant-level intrusions while human crossings remain silent.", ALERT_RED)
]

for idx, (h_title, h_desc, h_col) in enumerate(hw_components):
    col = idx % 2
    row = idx // 2
    x = Inches(0.8 + col * 5.95)
    y = Inches(1.7 + row * 2.45)

    card = s8.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, x, y, Inches(5.75), Inches(2.25))
    card.fill.solid()
    card.fill.fore_color.rgb = CARD_BG
    card.line.color.rgb = h_col
    card.line.width = Pt(1.5)

    tb = s8.shapes.add_textbox(x + Inches(0.25), y + Inches(0.2), Inches(5.25), Inches(1.85))
    tf = tb.text_frame
    tf.word_wrap = True
    p = tf.paragraphs[0]
    p.text = h_title
    p.font.size = Pt(16)
    p.font.bold = True
    p.font.color.rgb = h_col
    p.space_after = Pt(8)

    p2 = tf.add_paragraph()
    p2.text = h_desc
    p2.font.size = Pt(12)
    p2.font.color.rgb = TEXT_MUTED

add_footer(s8)

# ─── SLIDE 9: RESEARCH AND REFERENCES ──────────────────────────
s9 = prs.slides.add_slide(blank_layout)
set_slide_background(s9)
add_header(s9, "RESEARCH AND REFERENCES", "SCIENTIFIC & ACADEMIC GROUNDING")

refs = [
    ("Halperin, D., et al. (IEEE/ACM Transactions on Networking)", "Tool Release: Gathering 802.11n Channel State Information with Commodity Devices. Established the foundational mathematical model for physical-layer OFDM subcarrier amplitude extraction in wireless sensing."),
    ("Wang, Z., et al. (ACM MobiCom)", "Fresnel Zone Based Theory for Device-Free Human Motion Detection Using Wi-Fi. Details microwave diffraction and phase shift dynamics across first and second Fresnel zones at 2.4 GHz."),
    ("Espressif Systems Technical Documentation", "ESP32 Wi-Fi Physical Layer & CSI API Architecture (esp_wifi_set_csi_rx_cb). Guidance on extracting raw 128-byte complex I/Q matrix frames in real-time embedded environments."),
    ("World Wildlife Fund (WWF) & IUCN HEC Working Group", "Review of Non-Lethal Early Warning & Deterrence Systems for Asian Elephant Habitats. Demonstrates the urgent ecological demand for offline, low-cost, habituation-resistant perimeter alarms.")
]

for idx, (r_title, r_desc) in enumerate(refs):
    y = Inches(1.7 + idx * 1.22)
    card = s9.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(0.8), y, Inches(11.733), Inches(1.1))
    card.fill.solid()
    card.fill.fore_color.rgb = CARD_BG
    card.line.color.rgb = CARD_BORDER

    tb = s9.shapes.add_textbox(Inches(1.05), y + Inches(0.12), Inches(11.2), Inches(0.86))
    tf = tb.text_frame
    tf.word_wrap = True
    p = tf.paragraphs[0]
    p.text = r_title
    p.font.size = Pt(13)
    p.font.bold = True
    p.font.color.rgb = NEON_CYAN
    p.space_after = Pt(3)

    p2 = tf.add_paragraph()
    p2.text = r_desc
    p2.font.size = Pt(11)
    p2.font.color.rgb = TEXT_MUTED

add_footer(s9)

# ─── SLIDE 10: ROADMAP & FUTURE WORK ───────────────────────────
s10 = prs.slides.add_slide(blank_layout)
set_slide_background(s10)
add_header(s10, "FUTURE SCOPE & DEPLOYMENT ROADMAP", "SCALABILITY & IMPACT")

phases = [
    ("PHASE 1: PROTOTYPE (COMPLETED)", "3-TX to 1-RX corridor tripwire with on-node 10-step DSP pipeline, color TFT radar display, and elephant-specific audio siren alert.", SIGNAL_GREEN),
    ("PHASE 2: MESH CLUSTERING", "Extending coverage across 1 to 5 kilometers of forest boundary by chaining ESP-NOW mesh relay nodes without cell towers or trenching.", NEON_CYAN),
    ("PHASE 3: TARGETED DETERRENCE", "Integrating seismic ground vibration sensors, automated low-frequency elephant acoustic deterrents, and long-range LoRa forest ranger alerts.", LIME_YELLOW)
]

for idx, (p_title, p_desc, p_col) in enumerate(phases):
    x = Inches(0.8 + idx * 3.98)
    card = s10.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, x, Inches(1.7), Inches(3.78), Inches(4.8))
    card.fill.solid()
    card.fill.fore_color.rgb = CARD_BG
    card.line.color.rgb = p_col
    card.line.width = Pt(1.5)

    tb = s10.shapes.add_textbox(x + Inches(0.25), Inches(1.95), Inches(3.28), Inches(4.3))
    tf = tb.text_frame
    tf.word_wrap = True

    p = tf.paragraphs[0]
    p.text = f"MILESTONE {idx+1}"
    p.font.size = Pt(11)
    p.font.bold = True
    p.font.color.rgb = p_col
    p.space_after = Pt(8)

    p2 = tf.add_paragraph()
    p2.text = p_title
    p2.font.size = Pt(16)
    p2.font.bold = True
    p2.font.color.rgb = TEXT_WHITE
    p2.space_after = Pt(14)

    p3 = tf.add_paragraph()
    p3.text = p_desc
    p3.font.size = Pt(13)
    p3.font.color.rgb = TEXT_MUTED

add_footer(s10)

# Save presentation
out_pptx = os.path.abspath("C:/Users/dhanu/.gemini/antigravity/scratch/WiFi-CSI-Intrusion/presentation/WiFi_CSI_Perimeter_Radar_Presentation.pptx")
prs.save(out_pptx)
print(f"[SUCCESS] PowerPoint presentation saved: {out_pptx}")
