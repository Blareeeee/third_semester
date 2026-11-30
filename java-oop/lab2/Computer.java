package lab2;

public class Computer {
    public static final String NO_GPU = "нет";

    private String cpu;
    private int ramGb;
    private int storageGb;
    private String gpu;

    public Computer() {
        this.cpu = "не указан";
        this.ramGb = 0;
        this.storageGb = 0;
        this.gpu = NO_GPU;
    }

    public String getCpu() {
        return cpu;
    }

    public void setCpu(String cpu) {
        this.cpu = cpu;
    }

    public int getRamGb() {
        return ramGb;
    }

    public void setRamGb(int ramGb) {
        this.ramGb = ramGb;
    }

    public int getStorageGb() {
        return storageGb;
    }

    public void setStorageGb(int storageGb) {
        this.storageGb = storageGb;
    }

    public String getGpu() {
        return gpu;
    }

    public void setGpu(String gpu) {
        this.gpu = gpu;
    }

    public void showSpecs() {
        System.out.println("Процессор: " + cpu);
        System.out.println("Оперативная память: " + ramGb + " ГБ");
        System.out.println("Накопитель: " + storageGb + " ГБ");
        System.out.println("Видеокарта: " + gpu);
    }

    public boolean isGaming() {
        return !gpu.equals(NO_GPU);
    }

    public boolean isPowerful() {
        return ramGb >= 16;
    }
}