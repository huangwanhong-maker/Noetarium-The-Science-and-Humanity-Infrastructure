"""Editorial schematic for the peira news article. All marks are synthetic.
Run with Python and matplotlib. Writes PNG and SVG beside this script.
"""
from pathlib import Path
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle, FancyBboxPatch
from matplotlib.lines import Line2D

OUT = Path(__file__).with_suffix("")
BG, INK, MUTED = "#FFF8FB", "#392B45", "#66566F"
PURPLE, TEAL, PALE, BORDER = "#785291", "#327F7C", "#EEE6F0", "#CDBDD3"
plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 12, "svg.fonttype": "none"})
fig = plt.figure(figsize=(16, 10), dpi=150, facecolor=BG)
fig.text(.06, .94, "What research gets to observe", fontsize=29, color=INK, weight="bold")
fig.text(.06, .895, "peira connects study design with the limits of the available evidence", fontsize=15, color=MUTED)

panels = [(.06,.51,.42,.32),(.52,.51,.42,.32),(.06,.13,.42,.32),(.52,.13,.42,.32)]
titles = ["1  Experiments", "2  Surveys", "3  Follow-up", "4  Missing values"]
subtitles = ["Assignment reveals an outcome under A or B.",
             "Sampling reveals some members of a population.",
             "Observation can end before an event occurs.",
             "Some measurements are absent from a record."]
axes = []
for (x,y,w,h), title, sub in zip(panels, titles, subtitles):
    box = FancyBboxPatch((x,y),w,h,boxstyle="round,pad=0.008,rounding_size=0.012",
                         transform=fig.transFigure,facecolor="white",edgecolor=BORDER,linewidth=1,zorder=0)
    fig.add_artist(box)
    fig.text(x+.018,y+h-.04,title,fontsize=18,weight="bold",color=INK)
    fig.text(x+.018,y+h-.077,sub,fontsize=11.3,color=MUTED)
    a=fig.add_axes([x+.035,y+.035,w-.07,h-.13])
    a.set_xlim(0,1);a.set_ylim(0,1);a.axis("off");axes.append(a)

a=axes[0]
for row, yy in enumerate([.70,.27]):
    a.text(.0,yy,"A" if row==0 else "B",color=MUTED,va="center",fontsize=13)
    for col in range(6):
        xx=.17+col*.145
        seen=(col in [0,2,5]) if row==0 else (col not in [0,2,5])
        a.scatter([xx],[yy],s=320,facecolors=PURPLE if seen else PALE,
                  edgecolors=PURPLE if seen else BORDER,linewidths=1.2)
        if row==1:a.text(xx,-.05,str(col+1),ha="center",color=MUTED,fontsize=10)

a=axes[1]
chosen={0,3,6,9,11,14}
for j in range(15):
    xx=.12+(j%5)*.19; yy=.82-(j//5)*.32
    a.scatter([xx],[yy],s=270,facecolors=TEAL if j in chosen else PALE,
              edgecolors=TEAL if j in chosen else BORDER,linewidths=1.2)

a=axes[2]
for i,(end,event) in enumerate([(.36,True),(.68,False),(.54,True),(.9,False)]):
    yy=.85-i*.23
    a.plot([.08,end],[yy,yy],color=PURPLE,linewidth=3)
    a.scatter([.08],[yy],s=18,color=PURPLE)
    if event:a.scatter([end],[yy],s=65,color=PURPLE)
    else:
        a.plot([end,.94],[yy,yy],color=BORDER,linewidth=2,linestyle=(0,(3,3)))
        a.plot([end,end],[yy-.055,yy+.055],color=PURPLE,linewidth=2)
a.text(.1,-.08,"Time",color=MUTED,fontsize=10)
a.annotate("",xy=(.94,-.055),xytext=(.22,-.055),arrowprops={"arrowstyle":"->","color":MUTED},annotation_clip=False)
a.text(.97,.85,"event",color=MUTED,fontsize=9,va="center",ha="right")
a.text(.97,.62,"end of follow-up",color=MUTED,fontsize=9,va="center",ha="right",
       bbox={"facecolor":"white","edgecolor":"none","pad":1})

a=axes[3]
missing={(0,3),(1,1),(1,4),(2,0),(2,5),(3,2)}
for row in range(4):
    for col in range(6):
        xx=.04+col*.158; yy=.76-row*.23
        absent=(row,col) in missing
        a.add_patch(Rectangle((xx,yy),.125,.17,facecolor=PALE if absent else TEAL,
                              edgecolor=BORDER if absent else TEAL,linewidth=.8))
        if absent:a.text(xx+.0625,yy+.085,"?",ha="center",va="center",color=MUTED,fontsize=11)

fig.text(.06,.067,"Coloured marks: observed information     Pale marks: unobserved information",fontsize=11,color=INK)
fig.text(.06,.033,"Conceptual illustration for Noetarium news. Synthetic examples, not study results or an application screenshot.",
         fontsize=10,color=MUTED)
fig.savefig(str(OUT)+".png",dpi=150,facecolor=BG)
fig.savefig(str(OUT)+".svg",facecolor=BG)
plt.close(fig)
print(str(OUT)+".png")
