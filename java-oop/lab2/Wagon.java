package pizda;

public class Wagon extends RollingStock {

    private int seats;
    private int occupied;
    private boolean airConditioned;

    public Wagon(String number, String manufacturer, int yearBuilt,
                 int seats, boolean airConditioned) {
        super(number, manufacturer, yearBuilt);
        this.seats = seats;
        this.airConditioned = airConditioned;
        this.occupied = 0;
    }

    public int getSeats() {
        return seats;
    }
    public void setSeats(int seats) {
        this.seats = seats;
    }

    public int getOccupied() {
        return occupied;
    }
    public void setOccupied(int occupied) {
        this.occupied = occupied;
    }

    public boolean isAirConditioned() {
        return airConditioned;
    }
    public void setAirConditioned(boolean airConditioned) {
        this.airConditioned = airConditioned;
    }

    @Override
    public Wagon copy() {
        return new Wagon(getNumber(), getManufacturer(), getYearBuilt(), seats, airConditioned);
    }

    public void board(int count) {
        occupied = Math.min(seats, occupied + count);
    }

    public void unloadAll() {
        occupied = 0;
    }

    public int freeSeats() {
        return seats - occupied;
    }

    @Override
    public String describe() {
        return "Вагон " + super.describe() + ", мест: " + seats + ", занято: " + occupied
                + ", кондиционер: " + (airConditioned ? "да" : "нет");
    }
}