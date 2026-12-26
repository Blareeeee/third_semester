package pizda;

import java.util.ArrayList;
import java.util.List;

public class ElectricTrain extends RollingStock {

    private String model;
    private String route;
    private List<Wagon> wagons = new ArrayList<>();

    public ElectricTrain(String number, String manufacturer, int yearBuilt,
                         String model, String route) {
        super(number, manufacturer, yearBuilt);
        this.model = model;
        this.route = route;
    }

    public String getModel() {
        return model;
    }
    public void setModel(String model) {
        this.model = model;
    }

    public String getRoute() {
        return route;
    }
    public void setRoute(String route) {
        this.route = route;
    }

    public List<Wagon> getWagons() {
        return wagons;
    }
    public void setWagons(List<Wagon> wagons) {
        this.wagons = wagons;
    }

    @Override
    public ElectricTrain copy() {
        ElectricTrain result = new ElectricTrain(getNumber(), getManufacturer(),
                getYearBuilt(), model, route);
        for (Wagon wagon : wagons) {
            result.addWagon(wagon.copy());
        }
        return result;
    }

    public void addWagon(Wagon wagon) {
        wagons.add(wagon);
    }

    public int totalSeats() {
        int sum = 0;
        for (Wagon wagon : wagons) {
            sum += wagon.getSeats();
        }
        return sum;
    }

    public int wagonsCount() {
        return wagons.size();
    }

    @Override
    public String describe() {
        String text = "Электричка " + super.describe() + ", " + model
                + ", маршрут: " + route
                + ", вагонов: " + wagonsCount()
                + ", мест: " + totalSeats() + "\n";
        for (Wagon wagon : wagons) {
            text += "  " + wagon.describe() + "\n";
        }
        return text;
    }
}