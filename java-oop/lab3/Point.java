package lab3;

public record Point(int x, int y) {
    public Point {
        if (x < 1 || x > 100 || y < 1 || y > 100) {
            throw new IllegalArgumentException("Координаты от 1 до 100");
        }
    }

    public long walkTo(Point other) {
        return Math.round(30 * Math.hypot(x - other.x, y - other.y));
    }
}
