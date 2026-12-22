import numpy as np
import matplotlib.pyplot as plt
from matplotlib.widgets import Slider
import tkinter as tk
from tkinter import simpledialog

def compute_curve(tau):
    x = np.linspace(0, 1, 500)
    y = offset + (x ** tau) * multiplier
    return x, y

# --- Initial tau ---
initial_tau = 1.8
multiplier = 20000.0
offset = 0.0
x, y = compute_curve(initial_tau)

# --- Create figure ---
fig, ax = plt.subplots(figsize=(7, 5))
plt.subplots_adjust(bottom=0.25)

curve_line, = ax.plot(x, y, linewidth=2)

# --- Marker setup ---
marker_positions = [0.2, 0.8]
colors = ["red", "green"]
markers = []

for p, color in zip(marker_positions, colors):
    yp = offset + (p ** initial_tau) * multiplier
    vline, = ax.plot([p, p], [0, yp], color=color, linestyle="--")
    hline, = ax.plot([0, p], [yp, yp], color=color, linestyle="--")
    dot = ax.scatter([p], [yp], color=color)
    label = ax.text(p, yp, f"({p:.1f}, {yp:.0f} Hz)", color=color)
    markers.append((p, vline, hline, dot, label))

title_text = ax.set_title(f"y = {offset:.1f} + powf(adc, tau) * {multiplier:.1f}")
ax.set_xlabel("adc (0.0 → 1.0)")
ax.set_ylabel("y")
ax.grid(True)

# --- Slider ---
ax_tau = plt.axes([0.15, 0.1, 0.55, 0.03])
slider_tau = Slider(ax_tau, "tau", 0.0, 10.0, valinit=initial_tau)
slider_tau.valtext.set_x(1.02)
slider_tau.valtext.set_horizontalalignment("left")


def update_plot(tau):
    x, y = compute_curve(tau)
    curve_line.set_ydata(y)

    for (p, vline, hline, dot, label) in markers:
        yp = offset + (p ** tau) * multiplier
        vline.set_ydata([0, yp])
        hline.set_xdata([0, p])
        hline.set_ydata([yp, yp])
        dot.set_offsets([[p, yp]])
        label.set_position((p, yp))
        label.set_text(f"({p:.1f}, {yp:.0f} Hz)")

    fig.canvas.draw_idle()


def slider_changed(val):
    tau = slider_tau.val
    update_plot(tau)

slider_tau.on_changed(slider_changed)


# Tk root for dialogs (hidden)
root = tk.Tk()
root.withdraw()

def on_click(event):

    # Force a draw so the title's bbox is valid
    fig.canvas.draw()
    renderer = fig.canvas.get_renderer()

    # --- Tau label click ---
    bbox = slider_tau.valtext.get_window_extent(renderer)
    if bbox.contains(event.x, event.y):
        current_tau = slider_tau.val
        new_tau = simpledialog.askfloat(
            "Set tau",
            "Enter new tau (0–10):",
            initialvalue=current_tau,
            minvalue=0.0,
            maxvalue=10.0,
            parent=root,
        )
        if new_tau is not None:
            slider_tau.set_val(new_tau)
        return

    # --- Title text click ---
    bbox = title_text.get_window_extent(renderer)
    if bbox.contains(event.x, event.y):
        # Ask for multiplier
        new_mult = simpledialog.askfloat(
            "Set multiplier",
            "Enter new multiplier:",
            initialvalue=multiplier,
            parent=root
        )
        if new_mult is None:
            return

        # Ask for offset
        new_offset = simpledialog.askfloat(
            "Set offset",
            "Enter new offset:",
            initialvalue=offset,
            parent=root
        )
        if new_offset is None:
            return

        globals()['multiplier'] = new_mult
        globals()['offset'] = new_offset

        title_text.set_text(
            f"y = {offset:.1f} + powf(adc, tau) * {multiplier:.1f}"
        )

        update_plot(slider_tau.val)
        ax.relim()
        ax.autoscale_view()
        fig.canvas.draw_idle()

        return



fig.canvas.mpl_connect("button_press_event", on_click)

plt.show()
root.destroy()
