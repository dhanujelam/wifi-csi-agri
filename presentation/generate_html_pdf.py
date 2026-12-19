import os
import subprocess

html_content = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<title>Wi-Fi CSI Perimeter Radar - Presentation</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=Inter:wght@400;600;700;800;900&display=swap');

  @page {
    size: 16in 9in;
    margin: 0;
  }

  * {
    box-sizing: border-box;
    margin: 0;
    padding: 0;
    font-family: 'Inter', -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif;
  }

  body {
    background-color: #070A11;
    color: #F8FAFC;
    -webkit-print-color-adjust: exact;
    print-color-adjust: exact;
  }

  .slide {
    width: 16in;
    height: 9in;
    padding: 0.7in 0.9in 0.6in 0.9in;
    position: relative;
    page-break-after: always;
    display: flex;
    flex-direction: column;
    justify-content: space-between;
    background: radial-gradient(circle at 80% 20%, #151F38 0%, #0B0F19 70%);
    overflow: hidden;
  }

  /* Header */
  .slide-header {
    display: flex;
    justify-content: space-between;
    align-items: flex-start;
    margin-bottom: 0.35in;
  }

  .header-left .category {
    font-size: 0.16in;
    font-weight: 700;
    letter-spacing: 0.08em;
    color: #00E5FF;
    text-transform: uppercase;
    margin-bottom: 0.06in;
  }

  .header-left .title {
    font-size: 0.38in;
    font-weight: 900;
    letter-spacing: -0.02em;
    color: #E2F952;
    text-transform: uppercase;
    line-height: 1.1;
  }

  .event-badge {
    text-align: right;
  }

  .event-badge .hacks-logo {
    font-size: 0.28in;
    font-weight: 900;
    color: #FFFFFF;
    letter-spacing: 0.05em;
  }

  .event-badge .hacks-logo span {
    color: #00E5FF;
  }

  .event-badge .tag {
    font-size: 0.13in;
    color: #94A3B8;
    letter-spacing: 0.05em;
    margin-top: 0.02in;
  }

  /* Footer */
  .slide-footer {
    display: flex;
    justify-content: space-between;
    align-items: center;
    border-top: 1px solid #1E293B;
    padding-top: 0.14in;
    margin-top: auto;
  }

  .footer-text-left {
    font-size: 0.13in;
    color: #64748B;
    font-weight: 600;
  }

  .footer-text-right {
    font-size: 0.13in;
    color: #94A3B8;
    font-weight: 600;
  }

  /* Slide 1 - Title */
  .title-hero {
    margin: auto 0;
    background: rgba(21, 30, 51, 0.75);
    border: 1.5px solid #223055;
    border-radius: 0.25in;
    padding: 0.6in 0.7in;
    box-shadow: 0 20px 40px rgba(0,0,0,0.4);
  }

  .hero-category {
    font-size: 0.18in;
    font-weight: 800;
    color: #00E5FF;
    letter-spacing: 0.1em;
    text-transform: uppercase;
    margin-bottom: 0.15in;
  }

  .hero-title {
    font-size: 0.58in;
    font-weight: 900;
    color: #E2F952;
    line-height: 1.05;
    margin-bottom: 0.15in;
  }

  .hero-subtitle {
    font-size: 0.26in;
    font-weight: 700;
    color: #FFFFFF;
    margin-bottom: 0.2in;
  }

  .hero-desc {
    font-size: 0.18in;
    line-height: 1.5;
    color: #94A3B8;
    max-width: 11in;
  }

  .hero-tags {
    display: flex;
    gap: 0.15in;
    margin-top: 0.25in;
  }

  .hero-tag {
    background: #0D1627;
    border: 1px solid #00E5FF;
    color: #00E5FF;
    font-size: 0.13in;
    font-weight: 700;
    padding: 0.06in 0.16in;
    border-radius: 0.3in;
  }

  /* Slide 2 - Cards 4-grid */
  .grid-4 {
    display: grid;
    grid-template-columns: repeat(4, 1fr);
    gap: 0.25in;
    flex-grow: 1;
    margin-bottom: 0.2in;
  }

  .card-lim {
    background: #151E33;
    border-radius: 0.2in;
    padding: 0.35in 0.3in;
    display: flex;
    flex-direction: column;
    border-top: 4px solid #F59E0B;
    border-left: 1px solid #223055;
    border-right: 1px solid #223055;
    border-bottom: 1px solid #223055;
  }

  .card-lim.red { border-top-color: #EF4444; }
  .card-lim.amber { border-top-color: #F59E0B; }
  .card-lim.gray { border-top-color: #64748B; }

  .lim-badge {
    font-size: 0.13in;
    font-weight: 800;
    color: #F59E0B;
    margin-bottom: 0.1in;
  }
  .card-lim.red .lim-badge { color: #EF4444; }
  .card-lim.gray .lim-badge { color: #94A3B8; }

  .lim-title {
    font-size: 0.22in;
    font-weight: 800;
    color: #FFFFFF;
    margin-bottom: 0.15in;
    line-height: 1.2;
  }

  .lim-desc {
    font-size: 0.15in;
    line-height: 1.5;
    color: #94A3B8;
  }

  /* Slide 3 - Abstract */
  .abstract-layout {
    display: grid;
    grid-template-columns: 1.15fr 1fr;
    gap: 0.35in;
    flex-grow: 1;
    margin-bottom: 0.2in;
  }

  .abstract-box {
    background: #151E33;
    border: 1px solid #223055;
    border-radius: 0.2in;
    padding: 0.35in 0.4in;
    display: flex;
    flex-direction: column;
    justify-content: center;
  }

  .abs-kicker {
    font-size: 0.14in;
    font-weight: 800;
    color: #00E5FF;
    letter-spacing: 0.08em;
    margin-bottom: 0.08in;
  }

  .abs-heading {
    font-size: 0.26in;
    font-weight: 800;
    color: #FFFFFF;
    margin-bottom: 0.18in;
  }

  .abs-list {
    list-style: none;
    display: flex;
    flex-direction: column;
    gap: 0.14in;
  }

  .abs-list li {
    font-size: 0.15in;
    line-height: 1.45;
    color: #CBD5E1;
    position: relative;
    padding-left: 0.22in;
  }

  .abs-list li::before {
    content: "■";
    position: absolute;
    left: 0;
    color: #00E5FF;
    font-size: 0.12in;
  }

  .pillars-col {
    display: flex;
    flex-direction: column;
    gap: 0.2in;
    justify-content: center;
  }

  .pillar-card {
    background: #151E33;
    border-radius: 0.16in;
    padding: 0.25in 0.3in;
    border-left: 4px solid #00E5FF;
  }
  .pillar-card.green { border-left-color: #10B981; }
  .pillar-card.yellow { border-left-color: #E2F952; }

  .pillar-title {
    font-size: 0.19in;
    font-weight: 800;
    color: #00E5FF;
    margin-bottom: 0.06in;
  }
  .pillar-card.green .pillar-title { color: #10B981; }
  .pillar-card.yellow .pillar-title { color: #E2F952; }

  .pillar-desc {
    font-size: 0.14in;
    line-height: 1.4;
    color: #94A3B8;
  }

  /* Slide 4 - Architecture */
  .arch-layout {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 0.35in;
    flex-grow: 1;
    margin-bottom: 0.2in;
  }

  .arch-box {
    background: #151E33;
    border: 1px solid #223055;
    border-radius: 0.2in;
    padding: 0.35in 0.4in;
    display: flex;
    flex-direction: column;
    justify-content: space-around;
  }

  .spec-grid {
    display: flex;
    flex-direction: column;
    gap: 0.18in;
  }

  .spec-item {
    background: #151E33;
    border: 1px solid #223055;
    border-radius: 0.14in;
    padding: 0.2in 0.25in;
  }

  .spec-item-title {
    font-size: 0.17in;
    font-weight: 800;
    color: #10B981;
    margin-bottom: 0.05in;
  }

  .spec-item-desc {
    font-size: 0.14in;
    color: #94A3B8;
    line-height: 1.35;
  }

  /* Slide 5 - DSP Pipeline (10 stages) */
  .dsp-grid {
    display: grid;
    grid-template-columns: repeat(5, 1fr);
    grid-template-rows: repeat(2, 1fr);
    gap: 0.2in;
    flex-grow: 1;
    margin-bottom: 0.2in;
  }

  .dsp-card {
    background: #151E33;
    border: 1px solid #223055;
    border-radius: 0.14in;
    padding: 0.2in 0.2in;
    display: flex;
    flex-direction: column;
  }

  .dsp-card.highlight {
    border: 1.5px solid #00E5FF;
    background: #111A30;
  }

  .dsp-num {
    font-size: 0.12in;
    font-weight: 800;
    color: #E2F952;
    margin-bottom: 0.05in;
    text-transform: uppercase;
  }

  .dsp-name {
    font-size: 0.17in;
    font-weight: 800;
    color: #FFFFFF;
    margin-bottom: 0.08in;
    line-height: 1.2;
  }

  .dsp-detail {
    font-size: 0.13in;
    line-height: 1.4;
    color: #94A3B8;
  }

  /* Slide 6 - Targets */
  .targets-grid {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 0.3in;
    flex-grow: 1;
    margin-bottom: 0.2in;
  }

  .target-card {
    background: #151E33;
    border-radius: 0.2in;
    padding: 0.4in 0.35in;
    display: flex;
    flex-direction: column;
    border: 2px solid #10B981;
  }

  .target-card.amber { border-color: #F59E0B; }
  .target-card.red { border-color: #EF4444; }

  .target-badge {
    font-size: 0.24in;
    font-weight: 900;
    color: #10B981;
    margin-bottom: 0.1in;
  }
  .target-card.amber .target-badge { color: #F59E0B; }
  .target-card.red .target-badge { color: #EF4444; }

  .target-score {
    font-size: 0.18in;
    font-weight: 700;
    color: #FFFFFF;
    margin-bottom: 0.08in;
  }

  .target-impact {
    font-size: 0.15in;
    font-weight: 800;
    color: #00E5FF;
    margin-bottom: 0.18in;
  }

  .target-desc {
    font-size: 0.15in;
    line-height: 1.5;
    color: #94A3B8;
  }

  /* Slide 7 - EXACT 6-CARD REPLICA */
  .grid-6 {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    grid-template-rows: repeat(2, 1fr);
    gap: 0.28in;
    flex-grow: 1;
    margin-bottom: 0.2in;
  }

  .card-feat {
    background: #151E33;
    border: 1px solid #223055;
    border-radius: 0.2in;
    padding: 0.3in 0.35in;
    display: flex;
    flex-direction: column;
    box-shadow: 0 10px 25px rgba(0,0,0,0.3);
  }

  .feat-icon-bubble {
    width: 0.65in;
    height: 0.65in;
    border-radius: 50%;
    display: flex;
    align-items: center;
    justify-content: center;
    font-size: 0.28in;
    margin-bottom: 0.18in;
  }

  .bubble-orange { background: #F59E0B; color: #000; }
  .bubble-blue { background: #3B82F6; color: #FFF; }
  .bubble-gray { background: #E2E8F0; color: #000; }
  .bubble-cyan { background: #06B6D4; color: #000; }
  .bubble-amber { background: #EA580C; color: #FFF; }
  .bubble-green { background: #10B981; color: #000; }

  .feat-title {
    font-size: 0.23in;
    font-weight: 800;
    color: #FFFFFF;
    margin-bottom: 0.08in;
  }

  .feat-desc {
    font-size: 0.15in;
    line-height: 1.45;
    color: #94A3B8;
  }

  /* Slide 8 - Prototype */
  .grid-2x2 {
    display: grid;
    grid-template-columns: 1fr 1fr;
    grid-template-rows: 1fr 1fr;
    gap: 0.3in;
    flex-grow: 1;
    margin-bottom: 0.2in;
  }

  .proto-card {
    background: #151E33;
    border-radius: 0.2in;
    padding: 0.35in 0.4in;
    display: flex;
    flex-direction: column;
    border-left: 5px solid #E2F952;
  }

  .proto-card.cyan { border-left-color: #00E5FF; }
  .proto-card.green { border-left-color: #10B981; }
  .proto-card.red { border-left-color: #EF4444; }

  .proto-title {
    font-size: 0.23in;
    font-weight: 800;
    color: #E2F952;
    margin-bottom: 0.1in;
  }
  .proto-card.cyan .proto-title { color: #00E5FF; }
  .proto-card.green .proto-title { color: #10B981; }
  .proto-card.red .proto-title { color: #EF4444; }

  .proto-desc {
    font-size: 0.15in;
    line-height: 1.5;
    color: #CBD5E1;
  }

  /* Slide 9 - References */
  .refs-stack {
    display: flex;
    flex-direction: column;
    gap: 0.2in;
    flex-grow: 1;
    margin-bottom: 0.2in;
    justify-content: center;
  }

  .ref-card {
    background: #151E33;
    border: 1px solid #223055;
    border-radius: 0.14in;
    padding: 0.22in 0.35in;
  }

  .ref-author {
    font-size: 0.18in;
    font-weight: 800;
    color: #00E5FF;
    margin-bottom: 0.05in;
  }

  .ref-detail {
    font-size: 0.14in;
    line-height: 1.45;
    color: #94A3B8;
  }

  /* Slide 10 - Roadmap */
  .roadmap-grid {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    gap: 0.3in;
    flex-grow: 1;
    margin-bottom: 0.2in;
  }

  .road-card {
    background: #151E33;
    border: 1.5px solid #10B981;
    border-radius: 0.2in;
    padding: 0.4in 0.35in;
    display: flex;
    flex-direction: column;
  }

  .road-card.cyan { border-color: #00E5FF; }
  .road-card.yellow { border-color: #E2F952; }

  .road-tag {
    font-size: 0.14in;
    font-weight: 800;
    color: #10B981;
    margin-bottom: 0.1in;
  }
  .road-card.cyan .road-tag { color: #00E5FF; }
  .road-card.yellow .road-tag { color: #E2F952; }

  .road-title {
    font-size: 0.22in;
    font-weight: 800;
    color: #FFFFFF;
    margin-bottom: 0.18in;
    line-height: 1.25;
  }

  .road-desc {
    font-size: 0.15in;
    line-height: 1.5;
    color: #94A3B8;
  }
</style>
</head>
<body>

<!-- SLIDE 1: TITLE SLIDE -->
<div class="slide">
  <div class="slide-header">
    <div class="header-left">
      <div class="category">K! HACKS 4.0 | CEG TECH FORUM</div>
      <div class="title" style="visibility: hidden;">HEADER</div>
    </div>
    <div class="event-badge">
      <div class="hacks-logo">K! <span>HACKS</span> 4.0</div>
      <div class="tag">ANNA UNIVERSITY, CHENNAI</div>
    </div>
  </div>

  <div class="title-hero">
    <div class="hero-category">PROJECT SHOWCASE & PITCH DECK</div>
    <div class="hero-title">Wi-Fi CSI Perimeter Radar</div>
    <div class="hero-subtitle">Device-Free, Offline RF Tripwire for Human-Elephant Conflict Mitigation</div>
    <div class="hero-desc">
      Protecting agricultural lands and forest fringes using 2.4 GHz physical-layer Channel State Information (CSI). 
      Detects intruders, eliminates camera limitations, runs 100% offline on ESP32 microcontrollers, and classifies 
      targets based on multi-beam RF mass shadowing.
    </div>
    <div class="hero-tags">
      <div class="hero-tag">Zero Cameras</div>
      <div class="hero-tag">100% Offline</div>
      <div class="hero-tag">Multi-Corridor RF Fusion</div>
      <div class="hero-tag">52 OFDM Subcarriers</div>
      <div class="hero-tag">Elephant Siren Trigger</div>
    </div>
  </div>

  <div class="slide-footer">
    <div class="footer-text-left">College of Engineering Guindy | Anna University, Chennai — CEG Tech Forum</div>
    <div class="footer-text-right">Wi-Fi CSI Perimeter Intrusion Detection • Slide 1 of 10</div>
  </div>
</div>

<!-- SLIDE 2: PROBLEM STATEMENT -->
<div class="slide">
  <div class="slide-header">
    <div class="header-left">
      <div class="category">BACKGROUND & CONTEXT</div>
      <div class="title">PROBLEM STATEMENT & LIMITATIONS</div>
    </div>
    <div class="event-badge">
      <div class="hacks-logo">K! <span>HACKS</span> 4.0</div>
      <div class="tag">CEG TECH FORUM</div>
    </div>
  </div>

  <div class="grid-4">
    <div class="card-lim amber">
      <div class="lim-badge">LIMITATION 01</div>
      <div class="lim-title">Optical & CCTV Cameras</div>
      <div class="lim-desc">
        Complete failure in dense darkness, heavy monsoon rain, thick morning fog, and heavy forest canopy. High compute requirement, expensive solar arrays, lens occlusion, and privacy pushback in local settlements.
      </div>
    </div>

    <div class="card-lim red">
      <div class="lim-badge">LIMITATION 02</div>
      <div class="lim-title">Electric Fencing</div>
      <div class="lim-desc">
        High fatality rate for both humans and protected wildlife. Highly prone to deliberate line-cutting, falling timber damage, thousands of dollars in maintenance, and zero intelligence on intrusion location.
      </div>
    </div>

    <div class="card-lim amber">
      <div class="lim-badge">LIMITATION 03</div>
      <div class="lim-title">PIR Infrared Sensors</div>
      <div class="lim-desc">
        Rampant false positives triggered by thermal drift, radiant soil heat, swinging tree branches, wind gusts, and small rodents, causing rapid warning habituation among farmers and forest guards.
      </div>
    </div>

    <div class="card-lim gray">
      <div class="lim-badge">LIMITATION 04</div>
      <div class="lim-title">GPS & Radio Collars</div>
      <div class="lim-desc">
        Extremely invasive capture operations required. Only tracks specific tagged matriarchs or leaders, leaving solitary male bulls and untracked herds completely undetected until inside crops.
      </div>
    </div>
  </div>

  <div class="slide-footer">
    <div class="footer-text-left">College of Engineering Guindy | Anna University, Chennai — CEG Tech Forum</div>
    <div class="footer-text-right">Wi-Fi CSI Perimeter Intrusion Detection • Slide 2 of 10</div>
  </div>
</div>

<!-- SLIDE 3: SOLUTION ABSTRACT -->
<div class="slide">
  <div class="slide-header">
    <div class="header-left">
      <div class="category">PROPOSED INNOVATION</div>
      <div class="title">SOLUTION ABSTRACT: INVISIBLE RF TRIPWIRE</div>
    </div>
    <div class="event-badge">
      <div class="hacks-logo">K! <span>HACKS</span> 4.0</div>
      <div class="tag">CEG TECH FORUM</div>
    </div>
  </div>

  <div class="abstract-layout">
    <div class="abstract-box">
      <div class="abs-kicker">CORE PARADIGM SHIFT</div>
      <div class="abs-heading">Device-Free Physical Layer Sensing</div>
      <ul class="abs-list">
        <li><strong>Commodity 2.4 GHz Transceivers:</strong> Establishes an invisible multi-beam microwave tripwire along agricultural and forest borders using low-cost ESP32 nodes.</li>
        <li><strong>52 OFDM Subcarrier Inspection:</strong> Rather than simple RSSI or on/off beam breaking, the system extracts complex Channel State Information (CSI) matrix frames directly from hardware PHY.</li>
        <li><strong>Dielectric Mass Absorption:</strong> Biological tissue attenuates and diffracts RF wavefronts. By tracking spectral distortion vectors, moving targets generate unambiguous signatures.</li>
        <li><strong>Spatial Multi-Corridor Fusion:</strong> Multi-beam correlation separates a single human walking across a path from a massive 4-ton elephant herd blocking all Fresnel corridors.</li>
      </ul>
    </div>

    <div class="pillars-col">
      <div class="pillar-card">
        <div class="pillar-title">52 OFDM Subcarriers</div>
        <div class="pillar-desc">Sub-carrier level amplitude and phase tracking provides high spatial resolution without high-bandwidth radar hardware.</div>
      </div>
      <div class="pillar-card green">
        <div class="pillar-title">Multi-Corridor Spatial Fusion</div>
        <div class="pillar-desc">Three staggered TX beams create overlapping Fresnel zones. Spatial voting eliminates single-channel wind and bird noise.</div>
      </div>
      <div class="pillar-card yellow">
        <div class="pillar-title">100% Edge Autonomy</div>
        <div class="pillar-desc">Complete signal processing and decision logic executes locally on embedded ESP32 silicon. No SIM cards, cloud, or routers needed.</div>
      </div>
    </div>
  </div>

  <div class="slide-footer">
    <div class="footer-text-left">College of Engineering Guindy | Anna University, Chennai — CEG Tech Forum</div>
    <div class="footer-text-right">Wi-Fi CSI Perimeter Intrusion Detection • Slide 3 of 10</div>
  </div>
</div>

<!-- SLIDE 4: ARCHITECTURE AND SYSTEM DESIGN -->
<div class="slide">
  <div class="slide-header">
    <div class="header-left">
      <div class="category">HARDWARE & NETWORK TOPOLOGY</div>
      <div class="title">ARCHITECTURE & SYSTEM DESIGN</div>
    </div>
    <div class="event-badge">
      <div class="hacks-logo">K! <span>HACKS</span> 4.0</div>
      <div class="tag">CEG TECH FORUM</div>
    </div>
  </div>

  <div class="arch-layout">
    <div class="arch-box">
      <div>
        <div class="abs-kicker">PHYSICAL DEPLOYMENT TOPOLOGY</div>
        <div class="abs-heading" style="font-size: 0.22in; margin-bottom: 0.15in;">Tri-Corridor Fresnel Tripwire</div>
        <ul class="abs-list">
          <li><strong>Transmitters (TX1, TX2, TX3):</strong> Arranged in a vertical column with 0.5m inter-node spacing along boundary posts.</li>
          <li><strong>Sensing Corridor:</strong> 1.5m to 2.5m detection zone between transmitter array and the centralized Receiver Hub (RX).</li>
          <li><strong>Overlapping Fresnel Zones:</strong> 1st Fresnel zone radius r₁ = 0.25m at 2.4 GHz; vertically staggered beams eliminate ground blindspots.</li>
          <li><strong>Ground Clearance:</strong> Antennas mounted 0.5m above soil level to eliminate grass dampening and multi-path soil reflection.</li>
          <li><strong>Independent Power:</strong> Each TX node operates autonomously on an independent LiPo battery and solar charging module.</li>
        </ul>
      </div>
    </div>

    <div class="spec-grid">
      <div class="spec-item">
        <div class="spec-item-title">ESP-NOW Protocol</div>
        <div class="spec-item-desc">Connectionless, ultra-low latency 802.11 vendor action frames. Nodes communicate directly peer-to-peer with zero handshake, zero router, and zero IP network overhead.</div>
      </div>
      <div class="spec-item">
        <div class="spec-item-title">Forced 802.11g 24M OFDM PHY</div>
        <div class="spec-item-desc">Forces radio PHY into OFDM transmission mode, generating hardware CSI subcarrier matrix for every packet.</div>
      </div>
      <div class="spec-item">
        <div class="spec-item-title">Prime-Staggered Transmission Intervals</div>
        <div class="spec-item-desc">TX1 (40ms), TX2 (43ms), TX3 (47ms) -> ~70 frames/sec total throughput without radio collision or packet contention.</div>
      </div>
      <div class="spec-item">
        <div class="spec-item-title">Receiver Hub (RX Node)</div>
        <div class="spec-item-desc">Equipped with 1.8" ST7735 color TFT display, HW-478 RGB LED, tactile Tare button, and serial telemetry pipeline.</div>
      </div>
    </div>
  </div>

  <div class="slide-footer">
    <div class="footer-text-left">College of Engineering Guindy | Anna University, Chennai — CEG Tech Forum</div>
    <div class="footer-text-right">Wi-Fi CSI Perimeter Intrusion Detection • Slide 4 of 10</div>
  </div>
</div>

<!-- SLIDE 5: 10-STAGE DSP PIPELINE -->
<div class="slide">
  <div class="slide-header">
    <div class="header-left">
      <div class="category">EDGE COMPUTING ON ESP32</div>
      <div class="title">10-STAGE REAL-TIME DSP PIPELINE</div>
    </div>
    <div class="event-badge">
      <div class="hacks-logo">K! <span>HACKS</span> 4.0</div>
      <div class="tag">CEG TECH FORUM</div>
    </div>
  </div>

  <div class="dsp-grid">
    <div class="dsp-card">
      <div class="dsp-num">STAGE 01</div>
      <div class="dsp-name">Packet Ingestion</div>
      <div class="dsp-detail">MAC source validation and 128-byte raw buffer sanity check directly in the high-speed CSI interrupt hook.</div>
    </div>

    <div class="dsp-card">
      <div class="dsp-num">STAGE 02</div>
      <div class="dsp-name">Amplitude Extr.</div>
      <div class="dsp-detail">A[k] = √(re² + im²) across 64 subcarriers. Extracts real and imaginary channel response components.</div>
    </div>

    <div class="dsp-card">
      <div class="dsp-num">STAGE 03</div>
      <div class="dsp-name">Bin Pruning</div>
      <div class="dsp-detail">Extracts 52 valid data subcarriers; discards DC carrier, pilot tones, and non-linear outer guard channels.</div>
    </div>

    <div class="dsp-card highlight">
      <div class="dsp-num">STAGE 04</div>
      <div class="dsp-name">L2 Normalization</div>
      <div class="dsp-detail">Â[k] = 100 • A[k] / ||A||₂ cancels Automatic Gain Control (AGC) step changes and hardware amplifier drifts.</div>
    </div>

    <div class="dsp-card">
      <div class="dsp-num">STAGE 05</div>
      <div class="dsp-name">Spectral Distance</div>
      <div class="dsp-detail">Distortion D = (1/52) • Σ |Â[k] - Baseline[k]| measures spectral shape deviation against calibrated ambient floor.</div>
    </div>

    <div class="dsp-card">
      <div class="dsp-num">STAGE 06</div>
      <div class="dsp-name">Glitch Filtering</div>
      <div class="dsp-detail">Median-5 sliding filter strips impulse spikes followed by fast-attack exponential moving average smoothing.</div>
    </div>

    <div class="dsp-card highlight">
      <div class="dsp-num">STAGE 07</div>
      <div class="dsp-name">Z-Score Metric</div>
      <div class="dsp-detail">z = (D̃ - μ) / σ evaluates instantaneous distortion against statistically calibrated standard deviations.</div>
    </div>

    <div class="dsp-card">
      <div class="dsp-num">STAGE 08</div>
      <div class="dsp-name">RSSI Drop Cue</div>
      <div class="dsp-detail">dropDb = max(0, Base_RSSI - RSSI_ema). Physical signal attenuation confirms solid body line-of-sight blockage.</div>
    </div>

    <div class="dsp-card">
      <div class="dsp-num">STAGE 09</div>
      <div class="dsp-name">Motion Variance</div>
      <div class="dsp-detail">Rolling variance calculated over 25 samples catches ultra-slow stealth intrusions and lingering targets.</div>
    </div>

    <div class="dsp-card highlight">
      <div class="dsp-num">STAGE 10</div>
      <div class="dsp-name">Common-Mode Rej.</div>
      <div class="dsp-detail">z_adj = z - 0.70 • z_min isolates individual corridor breaches while subtracting widespread tree sway and rain noise.</div>
    </div>
  </div>

  <div class="slide-footer">
    <div class="footer-text-left">College of Engineering Guindy | Anna University, Chennai — CEG Tech Forum</div>
    <div class="footer-text-right">Wi-Fi CSI Perimeter Intrusion Detection • Slide 5 of 10</div>
  </div>
</div>

<!-- SLIDE 6: TARGET CLASSIFICATION LOGIC -->
<div class="slide">
  <div class="slide-header">
    <div class="header-left">
      <div class="category">HUMAN VS. ELEPHANT SEPARATION</div>
      <div class="title">TARGET CLASSIFICATION & DECISION LOGIC</div>
    </div>
    <div class="event-badge">
      <div class="hacks-logo">K! <span>HACKS</span> 4.0</div>
      <div class="tag">CEG TECH FORUM</div>
    </div>
  </div>

  <div class="targets-grid">
    <div class="target-card">
      <div class="target-badge">SMALL PERTURBATION</div>
      <div class="target-score">Threat Index: &lt; 35%</div>
      <div class="target-impact">Spatial Impact: ≤ 1 Beam Occlusion</div>
      <div class="target-desc">
        Triggered by hand wave gestures, foliage rustling in sudden wind gusts, small birds crossing, or small rodents. 
        The system records the fluctuation in the background noise floor but suppresses all alarms, eliminating farmer habituation.
      </div>
    </div>

    <div class="target-card amber">
      <div class="target-badge">HUMAN INTRUSION</div>
      <div class="target-score">Threat Index: 35% - 69%</div>
      <div class="target-impact">Spatial Impact: 1 to 2 Beams Disturbed</div>
      <div class="target-desc">
        A human crossing the perimeter corridor blocks 1 or 2 Fresnel beams. Moderate spectral distortion and localized RSSI drop. 
        Display illuminates Yellow with "WATCH / HUMAN INTRUSION", logging the breach silently without disturbing wildlife.
      </div>
    </div>

    <div class="target-card red">
      <div class="target-badge">ELEPHANT HERD</div>
      <div class="target-score">Threat Index: ≥ 70%</div>
      <div class="target-impact">Spatial Impact: ALL 3 Beams Shadowed</div>
      <div class="target-desc">
        A massive 4-ton elephant body creates massive dielectric absorption across the entire vertical RF aperture, simultaneously occluding Link 1, Link 2, and Link 3. 
        Instantly fires Red LED strobe and signals the laptop to sound the emergency elephant acoustic deterrent siren!
      </div>
    </div>
  </div>

  <div class="slide-footer">
    <div class="footer-text-left">College of Engineering Guindy | Anna University, Chennai — CEG Tech Forum</div>
    <div class="footer-text-right">Wi-Fi CSI Perimeter Intrusion Detection • Slide 6 of 10</div>
  </div>
</div>

<!-- SLIDE 7: FEASIBILITY AND UNIQUE SELLING POINTS (EXACT REPLICA) -->
<div class="slide">
  <div class="slide-header" style="margin-bottom: 0.25in;">
    <div class="header-left">
      <div class="title" style="font-size: 0.42in; color: #E2F952;">FEASIBILITY AND UNIQUE SELLING POINTS</div>
    </div>
    <div class="event-badge">
      <div class="hacks-logo">K! <span>HACKS</span> 4.0</div>
    </div>
  </div>

  <div class="grid-6">
    <!-- Card 1 -->
    <div class="card-feat">
      <div class="feat-icon-bubble bubble-orange">📷</div>
      <div class="feat-title">No camera</div>
      <div class="feat-desc">Works in the dark, with no privacy issue and no image data.</div>
    </div>

    <!-- Card 2 -->
    <div class="card-feat">
      <div class="feat-icon-bubble bubble-blue">🔌</div>
      <div class="feat-title">100% offline</div>
      <div class="feat-desc">The decision is made on the node. No SIM or internet needed.</div>
    </div>

    <!-- Card 3 -->
    <div class="card-feat">
      <div class="feat-icon-bubble bubble-gray">🔔</div>
      <div class="feat-title">Zone-specific response</div>
      <div class="feat-desc">Only the nearest unit fires, so animals get used to it less.</div>
    </div>

    <!-- Card 4 -->
    <div class="card-feat">
      <div class="feat-icon-bubble bubble-cyan">📚</div>
      <div class="feat-title">Size-class detection</div>
      <div class="feat-desc">Separates large animals from boar and humans before acting.</div>
    </div>

    <!-- Card 5 -->
    <div class="card-feat">
      <div class="feat-icon-bubble bubble-amber">₹</div>
      <div class="feat-title">Low cost, compact</div>
      <div class="feat-desc">ESP32-class nodes, not cameras or kilometres of fence.</div>
    </div>

    <!-- Card 6 -->
    <div class="card-feat">
      <div class="feat-icon-bubble bubble-green">☀️</div>
      <div class="feat-title">Solar and low power</div>
      <div class="feat-desc">Battery nodes that sleep and wake, for remote forest edges.</div>
    </div>
  </div>

  <div class="slide-footer">
    <div class="footer-text-left" style="display: flex; align-items: center; gap: 0.15in;">
      <span style="font-size: 0.18in;">🏛️</span>
      <span>College of Engineering Guindy | Anna University, Chennai — CEG Tech Forum (ISO 9001:2015)</span>
    </div>
    <div class="footer-text-right">Wi-Fi CSI Perimeter Intrusion Detection • Slide 7 of 10</div>
  </div>
</div>

<!-- SLIDE 8: HARDWARE IMPLEMENTATION -->
<div class="slide">
  <div class="slide-header">
    <div class="header-left">
      <div class="category">EXPERIMENTAL SETUP</div>
      <div class="title">PHYSICAL PROTOTYPE IMPLEMENTATION</div>
    </div>
    <div class="event-badge">
      <div class="hacks-logo">K! <span>HACKS</span> 4.0</div>
      <div class="tag">CEG TECH FORUM</div>
    </div>
  </div>

  <div class="grid-2x2">
    <div class="proto-card">
      <div class="proto-title">Transmitter Nodes (3 Units)</div>
      <div class="proto-desc">
        Constructed on compact protoboards with independent 1000mAh LiPo cells, 5V step-up boost converters, and rocker power switches. 
        Engineered with overhung PCB antenna orientation to guarantee 360-degree clear ground plane radiation.
      </div>
    </div>

    <div class="proto-card cyan">
      <div class="proto-title">Receiver Hub (RX Station)</div>
      <div class="proto-desc">
        Classic ESP32 interfacing an ST7735 1.8" 160x128 color TFT via high-speed SPI, an HW-478 common-cathode RGB LED, 
        and dual tactile interface switches. Features an on-node 6-page interactive dashboard running at 10 Hz.
      </div>
    </div>

    <div class="proto-card green">
      <div class="proto-title">Instant Noise Zeroing (1ms Tap)</div>
      <div class="proto-desc">
        A tactile Red Button tap executes a sub-millisecond ambient snapshot, zeroing instantaneous distortion and recalibrating 
        the baseline on the fly. Allows operators to clear environmental noise shifts instantly without system reboots.
      </div>
    </div>

    <div class="proto-card red">
      <div class="proto-title">Smart Laptop Sound Siren</div>
      <div class="proto-desc">
        USB serial telemetry linked to host station. High-decibel acoustic deterrent sound plays strictly when Elephant mass intrusion 
        is detected (Threat ≥ 70% or all 3 links occluded), preventing nuisance alarms during human farm visits.
      </div>
    </div>
  </div>

  <div class="slide-footer">
    <div class="footer-text-left">College of Engineering Guindy | Anna University, Chennai — CEG Tech Forum</div>
    <div class="footer-text-right">Wi-Fi CSI Perimeter Intrusion Detection • Slide 8 of 10</div>
  </div>
</div>

<!-- SLIDE 9: RESEARCH AND REFERENCES -->
<div class="slide">
  <div class="slide-header">
    <div class="header-left">
      <div class="category">SCIENTIFIC & ACADEMIC GROUNDING</div>
      <div class="title">RESEARCH AND REFERENCES</div>
    </div>
    <div class="event-badge">
      <div class="hacks-logo">K! <span>HACKS</span> 4.0</div>
      <div class="tag">CEG TECH FORUM</div>
    </div>
  </div>

  <div class="refs-stack">
    <div class="ref-card">
      <div class="ref-author">Halperin, D., Hu, W., Sheth, A., & Wetherall, D. (IEEE/ACM Transactions on Networking)</div>
      <div class="ref-detail">"Tool Release: Gathering 802.11n Channel State Information with Commodity Devices." Foundational paper establishing mathematical models for extracting OFDM subcarrier complex amplitude vectors for physical-layer sensing.</div>
    </div>

    <div class="ref-card">
      <div class="ref-author">Wang, Z., Zhang, J., et al. (ACM MobiCom)</div>
      <div class="ref-detail">"Fresnel Zone Based Theory for Device-Free Human Motion Detection Using Wi-Fi." Establishes the microwave diffraction, reflection, and phase shift boundary conditions governing physical-layer human detection in 2.4 GHz RF channels.</div>
    </div>

    <div class="ref-card">
      <div class="ref-author">Espressif Systems Technical Whitepapers</div>
      <div class="ref-detail">"ESP32 Wi-Fi Channel State Information (CSI) Hardware Implementation & API Reference." Architectural guide detailing real-time extraction of 128-byte raw complex I/Q matrix frames via <code>esp_wifi_set_csi_rx_cb</code>.</div>
    </div>

    <div class="ref-card">
      <div class="ref-author">World Wildlife Fund (WWF) & IUCN Asian Elephant Specialist Group</div>
      <div class="ref-detail">"Review of Human-Elephant Conflict Mitigation Strategies and Non-Lethal Early Warning Technologies." Emphasizes the critical global need for affordable, offline, privacy-safe perimeter tripwires resilient to habituation.</div>
    </div>
  </div>

  <div class="slide-footer">
    <div class="footer-text-left">College of Engineering Guindy | Anna University, Chennai — CEG Tech Forum</div>
    <div class="footer-text-right">Wi-Fi CSI Perimeter Intrusion Detection • Slide 9 of 10</div>
  </div>
</div>

<!-- SLIDE 10: ROADMAP & FUTURE SCOPE -->
<div class="slide">
  <div class="slide-header">
    <div class="header-left">
      <div class="category">SCALABILITY & IMPACT</div>
      <div class="title">FUTURE SCOPE & DEPLOYMENT ROADMAP</div>
    </div>
    <div class="event-badge">
      <div class="hacks-logo">K! <span>HACKS</span> 4.0</div>
      <div class="tag">CEG TECH FORUM</div>
    </div>
  </div>

  <div class="roadmap-grid">
    <div class="road-card">
      <div class="road-tag">MILESTONE 01 • COMPLETED</div>
      <div class="road-title">Physical Lab Prototype</div>
      <div class="road-desc">
        Complete 3-TX and 1-RX corridor tripwire with 10-stage on-node embedded DSP engine, 160x128 color TFT dashboard, 1ms tactile baseline zeroing, and serial acoustic elephant deterrent.
      </div>
    </div>

    <div class="road-card cyan">
      <div class="road-tag">MILESTONE 02 • IN PROGRESS</div>
      <div class="road-title">Long-Range Mesh Chaining</div>
      <div class="road-desc">
        Expanding coverage across 1 to 5 kilometers of forest boundary by chaining autonomous ESP-NOW relay nodes. Provides continuous virtual fence line without cell towers, optical cabling, or trenching.
      </div>
    </div>

    <div class="road-card yellow">
      <div class="road-tag">MILESTONE 03 • PLANNED</div>
      <div class="road-title">Multi-Modal Deterrence & LoRa</div>
      <div class="road-desc">
        Fusing seismic geophone ground sensors with automated directional infrasonic acoustic deterrents and Long-Range (LoRa) satellite/mesh alerts to dispatch rapid forest response rangers.
      </div>
    </div>
  </div>

  <div class="slide-footer">
    <div class="footer-text-left">College of Engineering Guindy | Anna University, Chennai — CEG Tech Forum</div>
    <div class="footer-text-right">Wi-Fi CSI Perimeter Intrusion Detection • Slide 10 of 10</div>
  </div>
</div>

</body>
</html>
"""

html_path = "C:/Users/dhanu/.gemini/antigravity/scratch/WiFi-CSI-Intrusion/presentation/presentation.html"
with open(html_path, "w", encoding="utf-8") as f:
    f.write(html_content)

print(f"[SUCCESS] Wrote HTML slide deck to {html_path}")
