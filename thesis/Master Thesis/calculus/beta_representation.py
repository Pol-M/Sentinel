import numpy as np, matplotlib
import matplotlib.pyplot as plt
from matplotlib.patches import Ellipse, Arc

# ---------- PARAMETRES (canvia'ls) ----------
beta  = np.radians(13)   # angle beta de disseny
delta = np.radians(15)   # inclinacio de la paret respecte a la vertical (dalt-dreta -> baix-esquerra)
r1    = 25.0             # radi de contacte amb la corda mes gruixuda (mm)
t_max = 11.0             # gruix maxim (mm)
casos = [("Rope 11 mm", 11, 11), ("Rope 7 mm", 7, 7), ("7 mm crushed 50%", 3.5, 7)]  # (titol, gruix t, alcada)
# --------------------------------------------
k = np.tan(beta)
n = np.array([np.cos(delta), -np.sin(delta)])   # normal de la paret (cap a la paret)
u = np.array([np.sin(delta),  np.cos(delta)])   # direccio de la paret (puja cap a la dreta)
D = r1*np.cos(beta) + t_max                     # distancia fixa pivot -> paret (mesurada sobre n)

fig, axs = plt.subplots(1, len(casos), figsize=(13, 5), sharey=True)
for ax, (tit, t, h) in zip(axs, casos):
    r   = (D - t)/np.cos(beta)             # radi del punt de contacte
    phi = np.log(r/r1)/k                   # punt de l'espiral que toca
    psi = (beta - delta) - phi             # gir de la cam: O->P ha de quedar a (beta - delta)
    ph  = np.linspace(-0.25, 1.3, 300); rr = r1*np.exp(k*ph)
    x, y = rr*np.cos(ph+psi), rr*np.sin(ph+psi)
    ax.fill(np.r_[0, x], np.r_[0, y], color='0.85'); ax.plot(x, y, 'k', lw=2.5)
    L = np.array([-30, 60])
    W = D*n[:, None] + u[:, None]*L        # paret
    ax.plot(W[0], W[1], 'C3', lw=3)
    P = r*np.array([np.cos(beta-delta), np.sin(beta-delta)])
    ax.add_patch(Ellipse(P + n*t/2, t, h, angle=np.degrees(-delta), color='orange', alpha=.8))
    ax.plot([0, P[0]], [0, P[1]], 'b--', lw=1.5)          # radi O-P
    ax.plot(*np.c_[P-12*n, P+8*n], 'g-', lw=1.2)          # normal per P
    ax.plot(*np.c_[0*n, D*n], 'g:', lw=1.2)               # normal per O
    ax.add_patch(Arc((0, 0), 28, 28, theta1=-np.degrees(delta), theta2=np.degrees(beta-delta), color='b', lw=2))
    ax.text(16, -9, r'$\beta=13^\circ$', color='b', fontsize=12)
    ax.plot(0, 0, 'ko'); ax.plot(*P, 'ro')
    ax.set_title(f"{tit}\nr = {r:.1f} mm, rotation = {np.degrees(phi):.0f}°", fontsize=10)
    ax.set_aspect('equal'); ax.set_xlim(-5, 45); ax.set_ylim(-20, 40); ax.grid(alpha=.25)
    print(f"{tit}: r = {r:.2f} mm, phi = {np.degrees(phi):.1f} deg")
import os
out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'figures', 'cam_log_spiral.png')
fig.savefig(out, dpi=200, bbox_inches='tight')   # figura per a la tesi
# plt.show()