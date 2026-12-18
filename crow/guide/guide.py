from pathlib import Path
from reportlab.pdfgen import canvas
from reportlab.pdfbase import pdfmetrics as fm
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.colors import HexColor
from reportlab.platypus import Paragraph
from reportlab.lib.styles import ParagraphStyle
from xml.sax.saxutils import escape
import os
os.chdir(Path(__file__).resolve().parents[1])
for name,font in [('R','Arial'),('B','Arial Bold'),('H','Trebuchet MS Bold'),('M','Andale Mono')]:
    fm.registerFont(TTFont(name,'/System/Library/Fonts/Supplemental/'+font+'.ttf'))
fm.registerFontFamily('R',normal='R',bold='B',italic='R',boldItalic='B')
c=canvas.Canvas('Phazerville-Crow-RC1.pdf',pagesize=(612,792))
c.setTitle('Phazerville + Crow | Quadrants RC1')
c.setSubject('Set up I2C mappings, play pitch and gates, and read Quadrants outputs from stock Crow')
c.setCreator('Phazerville RC1 user guides')
c.setAuthor('Phazerville community RC1')
ink='#122638'; green='#006855'; sky='#1450A0'; gray='#44596A'; line='#CBD7DC'; pale='#E6F5EF'; blue='#EEF4FB'
def rect(x,y,w,h,color,r=0):
    c.setFillColor(HexColor(color)); c.roundRect(x,792-y-h,w,h,r,stroke=0,fill=1)
def t(x,y,s,f='R',z=11,k=ink):
    c.setFont(f,z); c.setFillColor(HexColor(k)); c.drawString(x,792-y,s)
    assert fm.stringWidth(s,f,z)+x<580,(x,s)
def p(y,s,x=42,w=528,z=11.4,lead=15.4):
    a=Paragraph(s,ParagraphStyle('p',fontName='R',fontSize=z,leading=lead,textColor=HexColor(ink)))
    _,h=a.wrap(w,750)
    a.drawOn(c,x,792-y-h)
    return y+h
def page(i,tag,title):
    rect(42,30,6,12,green)
    t(55,40,'PHAZERVILLE    /    QUADRANTS RC1','B',9.6,green)
    t(400,40,tag,'M',9.7,gray)
    rect(42,54,528,1,line)
    t(41,96,title,'H',30)
    rect(42,747,528,1,line)
    t(42,765,'T41    /    B   MIDI + I2C                         CROW 4.0.5    /    LUA','M',9,gray)
    t(522,765,f'0{i} / 04','M',10,green)
def head(y,s): t(42,y,s,'H',16,green)
def code(y,lines):
    a=lines.split('\n')
    rect(42,y,528,16+len(a)*15,ink,6)
    for i,l in enumerate(a): t(55,y+18+i*15,l,'M',10.7,'#F0FFF9')
def row(y,left,right,i,w=193):
    rect(42,y,528,27,blue if i%2==0 else '#F7F9FA')
    t(51,y+18,left,'M',10.7,sky)
    t(42+w,y+18,right,'R',10.65)
def note(y,title,body):
    rect(42,y,528,64,pale,7)
    t(54,y+18,title,'B',11.2,green)
    assert p(y+24,body,54,503,10.9,14.6)<y+62
def step(y,num,title,body):
    rect(42,y,24,24,green,6)
    t(50,y+16,str(num),'B',11,'#FFFFFF')
    t(77,y+14,title,'B',12.4)
    return p(y+19,body,77,489,11,14.4)
def screen(x,y,base,caption):
    path='guide/screens/'+base+'.png'
    rect(x,y,164,86,ink,5)
    c.drawImage(path,x+4,792-y-82,156,78)
    t(x,y+101,caption,'B',9.7,gray)
def link(x,y,label,url):
    t(x,y,label,'B',10.8,sky)
    w=fm.stringWidth(label,'B',10.8)
    rect(x,y+2,w,.5,sky)
    c.linkURL(url,(x,792-y-4,x+w,792-y+12),relative=0)
page(1,'01   /   FIRST PATCH','Phazerville + Crow')
assert p(110,'Send pitch and gates from Crow to Quadrants, then read the results back over I²C. <b>Stock Crow v4.0.5 works.</b> The included phz.lua script adds ii.phz commands for this session. The RC1 firmware belongs on the Ornament &amp; Crime (O_C).')<163
rect(42,175,528,74,blue,6)
for x,name,sub in [(56,'Computer','Druid terminal'),(245,'Crow','I²C leader'),(435,'Quadrants','I²C follower')]:
    t(x,203,name,'H',15)
    t(x,225,sub,'R',11,gray)
for x,name in [(160,'USB'),(344,'I²C')]:
    t(x+9,199,name,'B',9.5,sky)
    t(x,222,'<---->','M',11,sky)
head(282,'Start with the example preset')
assert p(293,'New setup? Complete page 2 first. If the module already has the four mappings on page 2, open that preset in <b>B · MIDI + I2C</b>. Leave the outputs unpatched or monitoring muted while checking levels. A computer needs a USB data cable to Crow only.')<347
head(377,'Run the helper in memory')
assert p(389,'Install Druid from the link on page 4. Close other Crow serial clients. Open a terminal in the folder containing <b>phz.lua</b> and run these two commands in order.')<428
code(433,'druid run phz.lua\ndruid')
assert p(493,'Running a script replaces the current live script. Save any live edits first. <b>druid run</b> leaves the script in flash intact. At the Druid prompt, enter <b>ii.phz.help()</b> to see the commands.')<530
head(555,'Check pitch before patching a voice')
code(567,'ii.phz.cv(1, 2.5)\nii.phz.get("cv", 32)')
assert p(625,'Enter each line separately. Wait a moment after setting the voltage. Expect <b>I32 2.500 V</b>. After the reply, enter <b>ii.phz.cv(1, 0)</b> to return pitch to zero. See page 4 if the reply differs.')<665
note(677,'Play four notes','Patch O_C A to a 1 V/oct oscillator and C to an envelope gate input. Route the oscillator through a VCA controlled by that envelope. Bring monitoring up gently and enter <b>phz_phrase()</b>.')
c.showPage()
page(2,'02   /   SETUP','Build the example preset')
assert step(113,1,'Connect the bus with power off','Disconnect USB power too. Match GND, SDA and SCL on the two modules using the correct I²C cable. Crow marks ground with a white stripe. Use a T41 with a detected I²C expansion. Start with Crow as the only leader and use its default pull-ups and speed.')<181
assert step(189,2,'Select B and open Quadrants','Hold Z during power-up. Release it at USB Device Mode, then tap <b>B</b> with Z released. This chooses B for this boot. To select Quadrants, hold Z, click the right encoder, release both, choose Quadrants and short-click the right encoder.')<256
assert step(265,3,'Enable the follower and save global settings','Hold B for Config. Turn the left encoder one page past MIDI Maps to <b>I2C Maps</b>. Use the right encoder to select a row, click, turn and click again. Set <b>Follower On</b> and <b>Address 0x45</b>. Exit with A. Open the app list with Z + right click. Release both, highlight Quadrants and <b>long-press the right encoder</b> to save. Wait for completion. Reboot into B again.')<355
assert step(359,4,'Set up the top two applets','Double-press A for the top left or B for the top right. Select the applet name with the right encoder, click, choose and confirm. Exit with the same button. Set <b>AttenOff</b> on the left to 0 V offset and 100% gain. On the right set the first <b>Logic</b> function to <b>BUFA</b>.')<428
head(450,'Hold B, then set these four mappings on I2C Maps')
for i,(a,b) in enumerate([('I01    Input   +/-5 V','Pitch from Crow. Route to CV1 in the next step.'),('I02    Input    0-5 V','Gate from Crow. Route to TR3 in the next step.'),('I31    Output       C','Read the Logic gate from C.'),('I32    Output       A','Read the AttenOff CV from A.')]):
    row(460+i*25,a,b,i,182)
assert step(573,5,'Route the two inputs, then save the preset','Exit Config. Press <b>B + Y</b> for Input Mapping. Edit CV1 and TR3 with the right encoder. Turn past the native sources to find <b>I01</b> and <b>I02</b>. Confirm CV1 gain at 100% and TR3 at unity. Exit with A. Press <b>A + X</b>, turn the left encoder to <b>Save</b> and choose an unused slot with the right encoder. Click right to save. Return to page 1.')<660
note(674,'Two saves serve different purposes','The follower defaults to Off. Save global changes and reboot to apply them. The preset save keeps the applets and routes. Boot option B works with any preset letter.')
c.showPage()
page(3,'03   /   LUA','Play and read back')
assert p(112,'The number in each command selects a <b>mapping</b> from I01 to I32. Use 1 for I01. A mapping is an input, an output or off. The preset decides what each number controls. Input ranges are 0 to 5 V, ±5 V and 0 to 10 V. Several destinations can share an input. Assign each output source only once.')<164
for i,(a,b) in enumerate([
('ii.phz.cv(1, -2.5)','Set I01 to -2.5 V. The selected range limits CV.'),
('ii.phz.norm(1, 0.5)','Halfway through the range. On ±5 V this is 0 V.'),
('ii.phz.gate(2, 1)','Send 5 V to I02. The gate stays high.'),
('ii.phz.gate(2, 0)','Release the gate, including an active pulse on I02.'),
('ii.phz.pulse(2, 0.05)','From low, request a 50 ms pulse. Time is in seconds.'),
('ii.phz.get("cv", 31)','Ask for the most recent published value of C.'),
('ii.phz.get("cv", 32)','Ask for the most recent published value of A.')]):
    row(176+27*i,a,b,i,187)
head(397,'Check the gate')
assert p(408,'Enter one line at a time. Pause after a write and wait for each read to print before continuing. If a pulse is too short to see, use this held gate instead.')<444
code(452,'ii.phz.gate(2, 1)\nii.phz.get("cv", 31)\nii.phz.gate(2, 0)\nii.phz.get("cv", 31)')
assert p(539,'On the reference patch, Logic regenerates a 5 V input as a gate near <b>6 V</b> on C. The second read should print <b>0.000 V</b>. Readback is the applet value before the physical DAC.')<582
head(604,'Use replies in your script')
code(615,'''ii.phz.event = function(e, volts)
  if e.valid then print(e.arg, volts)
  else print(e.arg, e.error) end
end''')
assert p(700,'Place this after the helper in a Lua file. The callback receives the result later. A valid zero is a real value. An invalid output or timeout gives nil and a reason.')<742
c.showPage()
page(4,'04   /   REFERENCE','At the rack')
screen(42,115,'b-maps','01    Pitch input on I01')
screen(224,115,'optin-cv1-gain','02    CV1 at unity, TR3 on I02')
screen(406,115,'b-i31','03    Gate readback from C')
head(249,'If a check fails')
for i,(title,body) in enumerate([
('No I2C Maps','Select B again after reboot. A runs MIDI + Audio. X runs MTP + O_C Stock. Only B has this page. Check for a detected I²C expansion.'),
('No ii.phz','Run phz.lua again. The helper lives in the running script. Include its block once in a custom script, before any commands that use it.'),
('Timeout','Confirm Quadrants is running, Follower is On and the addresses match. For 0x46, change the local address in phz.lua too. Stop other leaders. Power down before checking cables.'),
('Invalid output','Use an Output mapping with a source. Check I31 = C and I32 = A. I01 and I02 are inputs. Read again after the preset has settled.'),
('Wrong level','Check Input Mapping, gain, range and Logic mode. For negative voltage choose ±5 V. A gate needs a low interval to trigger again.'),
('I2C dropped','Reduce traffic. Wait for replies before the next command. Allow one pulse at a time. Let phz_phrase() finish before sending commands.')]):
    y=264+i*52
    rect(42,y,528,.6,line)
    t(42,y+17,title,'B',11.2,green)
    assert p(y+5,body,161,409,10.7,14.3)<y+52
head(601,'Bring it into a larger patch')
assert p(611,'Like the <b>ii.i2m</b> library, this helper uses <b>ii.raw</b>. Include helpers in the same script. Keep ii.event_raw intact so other replies reach <b>ii.jf</b> and <b>ii.wsyn</b>. Give each device a unique address. To disable Phazerville I²C, select Follower Off in B, save globals and reboot.')<672
assert p(672,'<b>Test scope</b>  ·  Stock Crow 4.0.5 and RC1 passed CV and gate readback at 0x45. The Lua helper and phrase passed offline simulation. Live playback of this helper is still pending.',z=10.5,lead=13.4)<707
link(42,728,'Druid setup','https://github.com/monome/druid')
link(143,728,'Crow reference','https://monome.org/docs/crow/reference/#ii')
link(249,728,'Crow wiring','https://monome.org/docs/crow/')
link(342,728,'i2c2midi library','https://github.com/mreid/crow-i2c2midi')
link(457,728,'Official Crow v4.0.5','https://github.com/monome/crow/releases/tag/v4.0.5')
c.showPage()
c.save()
