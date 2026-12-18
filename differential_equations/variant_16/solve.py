"""Вариант 16. Задача Коши x' = t - x + 3 exp(x), x(-5) = 0."""
import csv
from fractions import Fraction
from math import exp, log2
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from scipy.integrate import solve_ivp

OUT = Path(__file__).resolve().parent
A, B = -5.0, -4.0
STEPS = (0.1, 0.05, 0.025, 0.0125)
METHODS = {"euler": "Эйлер", "rk4": "Рунге–Кутта 4", "nystrom": "Нюстрем 2"}
COLORS = ("#bc501e", "#3266bb", "#007669", "#864099", "#7d6503")


def f(t, x):
    return t - x + 3 * exp(x)


def rk4(t, x, h):
    k1 = f(t, x)
    k2 = f(t + h/2, x + h*k1/2)
    k3 = f(t + h/2, x + h*k2/2)
    k4 = f(t + h, x + h*k3)
    return x + h * (k1 + 2*k2 + 2*k3 + k4) / 6


def solve(method, h):
    n = round((B-A)/h)
    if n < 5 or abs(A+n*h-B) > 1e-12:
        raise ValueError("Для невязки требуется минимум 5 равных шагов на отрезке")
    t = np.linspace(A, B, n+1)
    x = np.zeros(n+1)
    for i in range(n):
        if method == "euler":
            x[i+1] = x[i] + h*f(t[i], x[i])
        elif method == "rk4" or (method == "nystrom" and i == 0):
            x[i+1] = rk4(t[i], x[i], h)
        elif method == "nystrom":
            x[i+1] = x[i-1] + 2*h*f(t[i], x[i])
        else:
            raise ValueError(method)
    return t, x


def residual(t, x):
    # Производная локального полинома по шести соседним узлам
    h = t[1]-t[0]
    r = np.empty_like(x)
    for i in range(len(x)):
        start = min(max(i-2, 0), len(x)-6)
        offsets = np.arange(start, start+6)-i
        moments = np.vander(offsets, 6, increasing=True).T
        w = np.linalg.solve(moments, [0, 1, 0, 0, 0, 0])
        r[i] = w @ x[start:start+6] / h - f(t[i], x[i])
    return r


def coefficients(m):
    # a для x и b для exp(x)
    a, b = [Fraction(0)], [Fraction(1)]
    for n in range(m):
        c = -5 if n == 0 else int(n == 1)
        a.append((c - a[n] + 3*b[n]) / (n+1))
        b.append(sum(k*a[k]*b[n+1-k] for k in range(1, n+2)) / (n+1))
    return a


def reference(step):
    sol = solve_ivp(lambda t, y: [f(t, y[0])], (A, B), [0.0],
                    method="DOP853", rtol=1e-13, atol=1e-15,
                    max_step=step, dense_output=True)
    if not sol.success:
        raise RuntimeError(sol.message)
    return lambda t: sol.sol(t)[0]


def save_csv(name, header, rows):
    with (OUT/name).open("w", newline="", encoding="utf-8") as file:
        writer = csv.writer(file, lineterminator="\n")
        writer.writerow(header)
        writer.writerows(rows)


def panels():
    fig, axes = plt.subplots(1, 2, figsize=(10, 3.7))
    for ax, title in zip(axes, ("Решение x(t)", "Абсолютная ошибка")):
        ax.set_title(title, loc="left", fontsize=12, weight="bold")
        ax.set_xlabel("t", loc="center", labelpad=0)
        ax.grid(alpha=.22)
        ax.spines[["top", "right"]].set_visible(False)
    axes[1].set_yscale("log")
    fig.subplots_adjust(left=.075, right=.985, bottom=.26, top=.88, wspace=.26)
    return fig, axes


def finish(fig, file):
    fig.legend(*fig.axes[0].get_legend_handles_labels(), loc="lower center",
               ncol=6, frameon=False, fontsize=10)
    fig.savefig(OUT/(file+".png"), dpi=200)
    plt.close(fig)


def main():
    ref = reference(.005)
    grid = np.linspace(A, B, 1001)
    check = np.max(abs(ref(grid)-reference(.01)(grid)))
    print("Контроль DOP853", check, "x(-4)", ref(B))
    assert check < 1e-11
    a = coefficients(20)
    assert a[1:6] == [-2, Fraction(-3, 2), 1, Fraction(7, 4), Fraction(-49, 40)]
    save_csv("coefficients.csv", ["n", "a_n"], enumerate(a))
    series = []
    for file, orders, end in [("taylor", (1, 2, 3, 4, 5), -4.5),
                              ("series", (5, 10, 15, 20), -4.5),
                              ("distance", (5, 10, 15, 20), B)]:
        fig, (left, right) = panels()
        t = np.linspace(A, end, 1001)
        exact = ref(t)
        left.plot(t, exact, "k--", lw=2, label="DOP853", zorder=5)
        for m, color in zip(orders, COLORS):
            x = np.polynomial.polynomial.polyval(t-A, np.array(a[:m+1], float))
            err = abs(x-exact)
            left.plot(t, x, color=color, label=f"m = {m}")
            right.plot(t, np.where(err > 1e-14, err, np.nan), color=color)
            series.append([file, m, end, x[-1], exact[-1], max(err)])
        finish(fig, file)
    save_csv("series.csv", ["plot","m","end","P_end","ref_end","max_error"], series)
    summary, nodes = [], []
    for method in METHODS:
        fig, (left, right) = panels()
        left.plot(grid, ref(grid), "k--", lw=1.6, label="DOP853", zorder=6)
        previous = None
        for h, color in zip(STEPS, COLORS):
            t, x = solve(method, h)
            r = residual(t, x)
            err = abs(x-ref(t))
            e = max(err)
            order = "" if previous is None else log2(previous/e)
            summary.append([method, h, x[-1], e, max(abs(r)), order])
            nodes.extend([method, h, *row] for row in zip(t, x, ref(t), err, r))
            previous = e
            left.plot(t, x, ".-", ms=3, color=color, label=f"h = {h:g}")
            right.plot(t[1:], err[1:], ".-", ms=3, color=color)
        assert abs(order-{"euler": 1, "rk4": 4, "nystrom": 2}[method]) < .2
        finish(fig, method)
    save_csv("metrics.csv", ["method","h","x_end","max_error","max_residual","p"], summary)
    save_csv("nodes.csv", ["method","h","t","x","reference","abs_error","residual"], nodes)
    for row in summary:
        print(*row)


if __name__ == "__main__":
    main()
