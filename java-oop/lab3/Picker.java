package lab3;

public final class Picker extends Worker {
    public Picker(String name) {
        super(name);
    }

    @Override
    protected boolean arrives() {
        return true;
    }

    long packingSeconds(long units) {
        return 45L * units;
    }
}
