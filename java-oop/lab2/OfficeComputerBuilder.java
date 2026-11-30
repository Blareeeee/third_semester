package lab2;

public class OfficeComputerBuilder extends ComputerBuilder {
    private String cpuModel;
    private int ramSize;
    private int storageSize;
    private String gpuModel;

    public OfficeComputerBuilder() {
        super("Офисный компьютер");
        this.cpuModel = "Intel Core i3";
        this.ramSize = 8;
        this.storageSize = 256;
        this.gpuModel = Computer.NO_GPU;
    }

    public String getCpuModel() {
        return cpuModel;
    }

    public void setCpuModel(String cpuModel) {
        this.cpuModel = cpuModel;
    }

    public int getRamSize() {
        return ramSize;
    }

    public void setRamSize(int ramSize) {
        this.ramSize = ramSize;
    }

    public int getStorageSize() {
        return storageSize;
    }

    public void setStorageSize(int storageSize) {
        this.storageSize = storageSize;
    }

    public String getGpuModel() {
        return gpuModel;
    }

    public void setGpuModel(String gpuModel) {
        this.gpuModel = gpuModel;
    }

    @Override
    public void buildCpu() {
        getComputer().setCpu(cpuModel);
        markStep();
    }

    @Override
    public void buildRam() {
        getComputer().setRamGb(ramSize);
        markStep();
    }

    @Override
    public void buildStorage() {
        getComputer().setStorageGb(storageSize);
        markStep();
    }

    @Override
    public void buildGpu() {
        getComputer().setGpu(gpuModel);
        markStep();
    }
}
