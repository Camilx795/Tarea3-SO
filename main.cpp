#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <random>
#include <chrono>
#include <thread>
#include <iomanip>
#include <cstdint>
#include <charconv>

using namespace std;

const uint64_t POINTER_BYTES = 4;

enum class AllocationMethod {
    CONTIGUOUS = 1,
    LINKED = 2,
    INDEXED = 3
};

struct Block {
    bool occupied = false;
    int64_t fileId = -1;
    int nextBlock = -1;
    bool indexBlock = false;
    vector<int> references;
};

struct Configuration {
    uint64_t diskMB = 0;
    uint64_t blockKB = 0;
    uint64_t minFileKB = 0;
    uint64_t maxFileKB = 0;
    AllocationMethod method;
};

struct FileRecord {
    int64_t id = 0;
    uint64_t sizeKB = 0;
    vector<int> physicalBlocks;
    int indexBlock = -1;
};

struct SpaceInfo {
    uint64_t freeBlocks = 0;
    uint64_t largestRun = 0;
    uint64_t freeRegions = 0;
    double fragmentation = 0;
};

uint64_t ceilDivision(uint64_t a, uint64_t b) {
    return a / b + (a % b != 0);
}

bool readPositiveNumber(const string& message, uint64_t& value) {
    string input;

    cout << message;

    if (!(cin >> input))
        return false;

    auto result = from_chars(
        input.data(),
        input.data() + input.size(),
        value
    );

    if (result.ec != errc() ||
        result.ptr != input.data() + input.size() ||
        value == 0) {
        cout << "Error: ingrese un entero positivo.\n";
        return false;
    }

    return true;
}

string methodName(AllocationMethod method) {
    switch (method) {
        case AllocationMethod::CONTIGUOUS:
            return "Contigua";

        case AllocationMethod::LINKED:
            return "Enlazada";

        case AllocationMethod::INDEXED:
            return "Indexada";
    }

    return "Desconocida";
}

bool configure(Configuration& config) {
    uint64_t option;

    cout << "========================================\n";
    cout << " SIMULADOR DE SISTEMAS OPERATIVOS\n";
    cout << " TAREA 3 - ASIGNACION DE ARCHIVOS\n";
    cout << "========================================\n\n";

    if (!readPositiveNumber(
            "Disco (MB): ", config.diskMB))
        return false;

    if (!readPositiveNumber(
            "Bloque (KB): ", config.blockKB))
        return false;

    if (!readPositiveNumber(
            "Archivo minimo (KB): ", config.minFileKB))
        return false;

    if (!readPositiveNumber(
            "Archivo maximo (KB): ", config.maxFileKB))
        return false;

    if (config.diskMB > 1048576) {
        cout << "Error: disco demasiado grande.\n";
        return false;
    }

    uint64_t totalKB = config.diskMB * 1024;

    if (config.blockKB > totalKB) {
        cout << "Error: el bloque supera al disco.\n";
        return false;
    }

    if (totalKB % config.blockKB != 0) {
        cout << "Error: el disco debe ser divisible "
             << "por el tamano del bloque.\n";
        return false;
    }

    uint64_t totalBlocks = totalKB / config.blockKB;

    if (totalBlocks > 1000000) {
        cout << "Error: maximo un millon de bloques.\n";
        return false;
    }

    if (config.minFileKB > config.maxFileKB) {
        cout << "Error: rango de archivos invalido.\n";
        return false;
    }

    if (config.maxFileKB > totalKB) {
        cout << "Error: el archivo supera al disco.\n";
        return false;
    }

    cout << "\nMecanismo de asignacion:\n";
    cout << "1. Contigua\n";
    cout << "2. Enlazada\n";
    cout << "3. Indexada\n";

    if (!readPositiveNumber("Opcion: ", option))
        return false;

    if (option > 3) {
        cout << "Error: mecanismo invalido.\n";
        return false;
    }

    config.method = static_cast<AllocationMethod>(option);

    uint64_t blockBytes = config.blockKB * 1024;

    if (config.method == AllocationMethod::INDEXED) {
        uint64_t indexCapacity =
            blockBytes / POINTER_BYTES;

        uint64_t required = ceilDivision(
            config.maxFileKB * 1024,
            blockBytes
        );

        if (required > indexCapacity) {
            cout << "Error: el archivo maximo supera "
                 << "la capacidad de un bloque indice.\n";
            return false;
        }

        if (required + 1 > totalBlocks) {
            cout << "Error: el archivo y su indice "
                 << "no caben en el disco.\n";
            return false;
        }
    }

    if (config.method == AllocationMethod::LINKED) {
        uint64_t required = ceilDivision(
            config.maxFileKB * 1024,
            blockBytes - POINTER_BYTES
        );

        if (required > totalBlocks) {
            cout << "Error: el archivo y sus punteros "
                 << "no caben en el disco.\n";
            return false;
        }
    }

    return true;
}

class FileSystem {
private:
    Configuration config;
    vector<Block> blocks;
    vector<FileRecord> files;

    uint64_t totalBlocks;
    uint64_t blockBytes;

    int64_t nextFileId = 1;

    uint64_t createdFiles = 0;
    uint64_t deletedFiles = 0;

    uint64_t totalAccesses = 0;
    uint64_t accessOperations = 0;

    double fragmentationSum = 0;
    double maxFragmentation = 0;

    uint64_t fragmentationSamples = 0;

    string terminationReason;

    mt19937 generator;

    uint64_t requiredDataBlocks(uint64_t sizeKB) const {
        uint64_t capacity = blockBytes;

        if (config.method == AllocationMethod::LINKED)
            capacity -= POINTER_BYTES;

        return ceilDivision(sizeKB * 1024, capacity);
    }

    SpaceInfo getSpaceInfo() const {
        SpaceInfo info;
        uint64_t currentRun = 0;

        for (const Block& block : blocks) {
            if (!block.occupied) {
                info.freeBlocks++;

                if (currentRun == 0)
                    info.freeRegions++;

                currentRun++;

                info.largestRun = max(
                    info.largestRun,
                    currentRun
                );
            } else {
                currentRun = 0;
            }
        }

        if (info.freeBlocks > 0) {
            info.fragmentation = 100.0 *
                (1.0 -
                static_cast<double>(info.largestRun) /
                info.freeBlocks);
        }

        return info;
    }

    void registerFragmentation() {
        SpaceInfo info = getSpaceInfo();

        fragmentationSum += info.fragmentation;
        fragmentationSamples++;

        maxFragmentation = max(
            maxFragmentation,
            info.fragmentation
        );

        cout << fixed << setprecision(2);

        cout << "Bloques libres: "
             << info.freeBlocks << "\n";

        cout << "Mayor segmento libre: "
             << info.largestRun << " bloques\n";

        cout << "Regiones libres: "
             << info.freeRegions << "\n";

        cout << "Fragmentacion externa: "
             << info.fragmentation << "%\n";
    }

    void occupyBlock(int position, int64_t fileId) {
        blocks[position].occupied = true;
        blocks[position].fileId = fileId;
    }

    bool allocateContiguous(FileRecord& file) {
        uint64_t required =
            requiredDataBlocks(file.sizeKB);

        SpaceInfo info = getSpaceInfo();

        if (info.freeBlocks < required) {
            terminationReason =
                "Espacio libre insuficiente.";
            return false;
        }

        uint64_t consecutive = 0;
        uint64_t start = 0;

        for (uint64_t i = 0; i < totalBlocks; i++) {
            if (!blocks[i].occupied) {
                if (consecutive == 0)
                    start = i;

                consecutive++;

                if (consecutive == required) {
                    for (uint64_t j = start;
                         j < start + required; j++) {

                        occupyBlock(
                            static_cast<int>(j),
                            file.id
                        );

                        file.physicalBlocks.push_back(
                            static_cast<int>(j)
                        );
                    }

                    return true;
                }
            } else {
                consecutive = 0;
            }
        }

        terminationReason =
            "Fragmentacion externa: no existe "
            "un segmento contiguo suficiente.";

        return false;
    }

    bool allocateLinked(FileRecord& file) {
        uint64_t required =
            requiredDataBlocks(file.sizeKB);

        SpaceInfo info = getSpaceInfo();

        if (info.freeBlocks < required) {
            terminationReason =
                "Espacio insuficiente para datos y punteros.";
            return false;
        }

        vector<int> selected;

        for (uint64_t i = 0;
             i < totalBlocks && selected.size() < required;
             i++) {

            if (!blocks[i].occupied)
                selected.push_back(static_cast<int>(i));
        }

        for (size_t i = 0; i < selected.size(); i++) {
            int current = selected[i];

            occupyBlock(current, file.id);

            if (i + 1 < selected.size())
                blocks[current].nextBlock = selected[i + 1];
            else
                blocks[current].nextBlock = -1;
        }

        file.physicalBlocks = selected;

        return true;
    }

    bool allocateIndexed(FileRecord& file) {
        uint64_t required =
            requiredDataBlocks(file.sizeKB);

        uint64_t indexCapacity =
            blockBytes / POINTER_BYTES;

        if (required > indexCapacity) {
            terminationReason =
                "Capacidad del bloque indice superada.";
            return false;
        }

        SpaceInfo info = getSpaceInfo();

        if (info.freeBlocks < required + 1) {
            terminationReason =
                "Espacio insuficiente para datos e indice.";
            return false;
        }

        vector<int> selected;

        for (uint64_t i = 0;
             i < totalBlocks &&
             selected.size() < required + 1;
             i++) {

            if (!blocks[i].occupied)
                selected.push_back(static_cast<int>(i));
        }

        file.indexBlock = selected[0];

        occupyBlock(file.indexBlock, file.id);
        blocks[file.indexBlock].indexBlock = true;

        for (size_t i = 1; i < selected.size(); i++) {
            int position = selected[i];

            occupyBlock(position, file.id);

            file.physicalBlocks.push_back(position);

            blocks[file.indexBlock].references.push_back(
                position
            );
        }

        return true;
    }

public:
    explicit FileSystem(const Configuration& configuration)
        : config(configuration),
          totalBlocks(
              configuration.diskMB * 1024 /
              configuration.blockKB
          ),
          blockBytes(configuration.blockKB * 1024),
          generator(random_device{}()) {

        blocks.resize(totalBlocks);
    }

    void displayConfiguration() const {
        cout << "\n===== CONFIGURACION DEL DISCO =====\n";

        cout << "Capacidad: "
             << config.diskMB << " MB\n";

        cout << "Tamano de bloque: "
             << config.blockKB << " KB\n";

        cout << "Cantidad de bloques: "
             << totalBlocks << "\n";

        cout << "Rango de archivos: "
             << config.minFileKB << " - "
             << config.maxFileKB << " KB\n";

        cout << "Mecanismo: "
             << methodName(config.method) << "\n";

        cout << "Tamano de puntero: "
             << POINTER_BYTES << " bytes\n";
    }

    bool createFile(uint64_t sizeKB) {
        FileRecord file;

        file.id = nextFileId;
        file.sizeKB = sizeKB;

        bool success = false;

        switch (config.method) {
            case AllocationMethod::CONTIGUOUS:
                success = allocateContiguous(file);
                break;

            case AllocationMethod::LINKED:
                success = allocateLinked(file);
                break;

            case AllocationMethod::INDEXED:
                success = allocateIndexed(file);
                break;
        }

        if (!success) {
            cout << "No se pudo crear el archivo de "
                 << sizeKB << " KB.\n";

            cout << "Motivo: "
                 << terminationReason << "\n";

            return false;
        }

        nextFileId++;
        createdFiles++;

        files.push_back(file);

        cout << "Archivo creado: " << file.id << "\n";
        cout << "Tamano: " << file.sizeKB << " KB\n";

        cout << "Bloques de datos: "
             << file.physicalBlocks.size() << "\n";

        if (file.indexBlock != -1) {
            cout << "Bloque indice: "
                 << file.indexBlock << "\n";
        }

        cout << "Bloques totales utilizados: "
             << file.physicalBlocks.size() +
                (file.indexBlock != -1 ? 1 : 0)
             << "\n";

        if (config.method == AllocationMethod::LINKED) {
            cout << "Espacio de punteros: "
                 << file.physicalBlocks.size() *
                    POINTER_BYTES
                 << " bytes\n";
        }

        cout << "Ubicaciones fisicas: ";

        for (int position : file.physicalBlocks)
            cout << position << " ";

        cout << "\n";

        registerFragmentation();

        return true;
    }

    bool createRandomFile() {
        uniform_int_distribution<uint64_t> distribution(
            config.minFileKB,
            config.maxFileKB
        );

        return createFile(distribution(generator));
    }

    bool deleteFile(int64_t id) {
        auto it = find_if(
            files.begin(),
            files.end(),
            [id](const FileRecord& file) {
                return file.id == id;
            }
        );

        if (it == files.end())
            return false;

        cout << "Archivo eliminado: "
             << it->id << "\n";

        cout << "Bloques liberados: ";

        for (int position : it->physicalBlocks) {
            blocks[position] = Block{};
            cout << position << " ";
        }

        if (it->indexBlock != -1) {
            blocks[it->indexBlock] = Block{};

            cout << it->indexBlock
                 << " (indice)";
        }

        cout << "\n";

        files.erase(it);
        deletedFiles++;

        registerFragmentation();

        return true;
    }

    void deleteRandomFile() {
        if (files.empty()) {
            cout << "No hay archivos para eliminar.\n";
            return;
        }

        uniform_int_distribution<size_t> distribution(
            0, files.size() - 1
        );

        int64_t id = files[distribution(generator)].id;

        deleteFile(id);
    }

    void accessRandomFile() {
        if (files.empty()) {
            cout << "No hay archivos para acceder.\n";
            return;
        }

        uniform_int_distribution<size_t> fileDistribution(
            0, files.size() - 1
        );

        const FileRecord& file =
            files[fileDistribution(generator)];

        uint64_t fileBytes = file.sizeKB * 1024;

        uniform_int_distribution<uint64_t>
            positionDistribution(0, fileBytes - 1);

        uint64_t logicalPosition =
            positionDistribution(generator);

        uint64_t payload = blockBytes;

        if (config.method == AllocationMethod::LINKED)
            payload -= POINTER_BYTES;

        uint64_t logicalBlock =
            logicalPosition / payload;

        uint64_t offset =
            logicalPosition % payload;

        int physicalBlock = -1;

        uint64_t accesses = 0;

        cout << "Archivo seleccionado: "
             << file.id << "\n";

        cout << "Posicion logica: "
             << logicalPosition << " bytes\n";

        cout << "Bloque logico: "
             << logicalBlock << "\n";

        switch (config.method) {
            case AllocationMethod::CONTIGUOUS:

                physicalBlock =
                    file.physicalBlocks.front() +
                    static_cast<int>(logicalBlock);

                accesses = 1;

                break;

            case AllocationMethod::LINKED:

                physicalBlock =
                    file.physicalBlocks.front();

                accesses = 1;

                cout << "Recorrido: "
                     << physicalBlock;

                for (uint64_t i = 0;
                     i < logicalBlock; i++) {

                    physicalBlock =
                        blocks[physicalBlock].nextBlock;

                    accesses++;

                    cout << " -> "
                         << physicalBlock;
                }

                cout << "\n";

                break;

            case AllocationMethod::INDEXED:

                cout << "Consultando bloque indice: "
                     << file.indexBlock << "\n";

                physicalBlock =
                    blocks[file.indexBlock]
                        .references[logicalBlock];

                accesses = 2;

                break;
        }

        uint64_t physicalPosition =
            static_cast<uint64_t>(physicalBlock) *
            blockBytes + offset;

        cout << "Bloque fisico: "
             << physicalBlock << "\n";

        cout << "Offset dentro del bloque: "
             << offset << " bytes\n";

        cout << "Direccion fisica: "
             << physicalPosition << " bytes\n";

        cout << "Accesos necesarios: "
             << accesses << "\n";

        totalAccesses += accesses;
        accessOperations++;
    }

    void displayDisk() const {
        SpaceInfo info = getSpaceInfo();

        cout << "\n===== ESTADO DEL DISCO =====\n";

        cout << "Bloques totales: "
             << totalBlocks << "\n";

        cout << "Bloques ocupados: "
             << totalBlocks - info.freeBlocks << "\n";

        cout << "Bloques libres: "
             << info.freeBlocks << "\n";

        uint64_t limit = min(
            totalBlocks,
            uint64_t(50)
        );

        cout << "Mapa del disco (primeros 50 bloques):\n";

        for (uint64_t i = 0; i < limit; i++) {
            cout << "[" << setw(2) << i << ":";

            if (!blocks[i].occupied)
                cout << "L";
            else if (blocks[i].indexBlock)
                cout << "I";
            else
                cout << blocks[i].fileId;

            cout << "] ";

            if ((i + 1) % 10 == 0)
                cout << "\n";
        }

        cout << "\nL = Libre | I = Indice\n";
        cout << "Numero = ID del archivo\n";
    }

    void displayStatistics(uint64_t seconds) const {
        SpaceInfo info = getSpaceInfo();

        uint64_t occupied =
            totalBlocks - info.freeBlocks;

        uint64_t usefulBytes = 0;

        for (const FileRecord& file : files)
            usefulBytes += file.sizeKB * 1024;

        uint64_t occupiedBytes =
            occupied * blockBytes;

        double utilization =
            100.0 * occupied / totalBlocks;

        double averageAccesses = 0;

        if (accessOperations > 0) {
            averageAccesses =
                static_cast<double>(totalAccesses) /
                accessOperations;
        }

        double averageFragmentation = 0;

        if (fragmentationSamples > 0) {
            averageFragmentation =
                fragmentationSum / fragmentationSamples;
        }

        cout << fixed << setprecision(2);

        cout << "\n========================================\n";
        cout << "       ESTADISTICAS FINALES\n";
        cout << "========================================\n";

        cout << "Mecanismo: "
             << methodName(config.method) << "\n";

        cout << "Motivo del termino: "
             << terminationReason << "\n";

        cout << "Tiempo simulado: "
             << seconds << " segundos\n";

        cout << "\n--- ARCHIVOS ---\n";

        cout << "Archivos creados: "
             << createdFiles << "\n";

        cout << "Archivos eliminados: "
             << deletedFiles << "\n";

        cout << "Archivos existentes: "
             << files.size() << "\n";

        cout << "\n--- UTILIZACION ---\n";

        cout << "Bloques totales: "
             << totalBlocks << "\n";

        cout << "Bloques ocupados: "
             << occupied << "\n";

        cout << "Bloques libres: "
             << info.freeBlocks << "\n";

        cout << "Espacio ocupado: "
             << occupiedBytes / 1024 << " KB\n";

        cout << "Espacio libre: "
             << info.freeBlocks * config.blockKB
             << " KB\n";

        cout << "Datos utiles almacenados: "
             << usefulBytes / 1024 << " KB\n";

        cout << "Espacio de metadata y desperdicio: "
             << occupiedBytes - usefulBytes
             << " bytes\n";

        cout << "Utilizacion del disco: "
             << utilization << "%\n";

        cout << "\n--- FRAGMENTACION ---\n";

        cout << "Fragmentacion externa final: "
             << info.fragmentation << "%\n";

        cout << "Fragmentacion externa promedio: "
             << averageFragmentation << "%\n";

        cout << "Fragmentacion externa maxima: "
             << maxFragmentation << "%\n";

        cout << "Mayor segmento libre: "
             << info.largestRun << " bloques\n";

        cout << "Cantidad de regiones libres: "
             << info.freeRegions << "\n";

        cout << "\n--- ACCESOS ---\n";

        cout << "Operaciones de acceso: "
             << accessOperations << "\n";

        cout << "Accesos totales a bloques: "
             << totalAccesses << "\n";

        cout << "Promedio de accesos: "
             << averageAccesses << "\n";

        if (accessOperations == 0) {
            cout << "No se realizaron accesos antes "
                 << "de finalizar.\n";
        }

        cout << "========================================\n";

        displayDisk();
    }

    void runSimulation(bool fastMode) {
        displayConfiguration();

        cout << "\n===== INICIO DE LA SIMULACION =====\n";

        if (fastMode)
            cout << "Modo rapido activado.\n";
        else
            cout << "Modo de tiempo real activado.\n";

        uint64_t seconds = 0;

        auto start = chrono::steady_clock::now();

        while (true) {
            seconds++;

            if (!fastMode) {
                this_thread::sleep_until(
                    start + chrono::seconds(seconds)
                );
            }

            if (seconds >= 30 && seconds % 5 == 0) {
                cout << "\n[t = " << seconds
                     << " s] ELIMINACION\n";

                deleteRandomFile();

                cout << "\n[t = " << seconds
                     << " s] ACCESO\n";

                accessRandomFile();
            }

            if (seconds % 2 == 0) {
                cout << "\n[t = " << seconds
                     << " s] CREACION\n";

                if (!createRandomFile())
                    break;
            }
        }

        cout << "\n===== FIN DE LA SIMULACION =====\n";

        displayStatistics(seconds);
    }
};

int main(int argc, char* argv[]) {
    bool fastMode = false;

    if (argc == 2 && string(argv[1]) == "--rapido") {
        fastMode = true;
    } else if (argc != 1) {
        cout << "Uso: ./simulador [--rapido]\n";
        return 1;
    }

    Configuration config{};

    if (!configure(config)) {
        cout << "Configuracion incorrecta.\n";
        return 1;
    }

    try {
        FileSystem fileSystem(config);
        fileSystem.runSimulation(fastMode);
    } catch (const exception& error) {
        cerr << "Error durante la simulacion: "
             << error.what() << "\n";
        return 1;
    }

    return 0;
}
