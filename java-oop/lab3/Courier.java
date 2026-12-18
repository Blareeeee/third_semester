package lab3;

import java.util.Random;

public final class Courier extends Worker {
    private final double absenceChance;
    private final int penalty;
    private final Random random;

    public Courier(String name) {
        this(name, 0, 0, new Random());
    }

    public Courier(String name, double absenceChance, int penalty, Random random) {
        super(name);
        if (!(absenceChance >= 0 && absenceChance <= 1) || penalty < 0 || random == null) {
            throw new IllegalArgumentException("Проверьте вероятность и штраф");
        }
        this.absenceChance = absenceChance;
        this.penalty = penalty;
        this.random = random;
    }

    @Override
    protected boolean arrives() {
        if (random.nextDouble() >= absenceChance) return true;
        fine(penalty);
        return false;
    }
}
