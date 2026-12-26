package pizda;

public abstract class RollingStock {

    private String number;
    private String manufacturer;
    private int yearBuilt;

    protected RollingStock(String number, String manufacturer, int yearBuilt) {
        this.number = number;
        this.manufacturer = manufacturer;
        this.yearBuilt = yearBuilt;
    }

    public String getNumber() {
        return number;
    }
    public void setNumber(String number) {
        this.number = number;
    }

    public String getManufacturer() {
        return manufacturer;
    }
    public void setManufacturer(String manufacturer) {
        this.manufacturer = manufacturer;
    }

    public int getYearBuilt() {
        return yearBuilt;
    }
    public void setYearBuilt(int yearBuilt) {
        this.yearBuilt = yearBuilt;
    }

    public abstract RollingStock copy();

    public int age(int currentYear) {
        return currentYear - yearBuilt;
    }

    public boolean isModern(int currentYear) {
        return age(currentYear) <= 10;
    }

    public String describe() {
        return "№" + number + " (" + manufacturer + ", " + yearBuilt + " г.)";
    }
}