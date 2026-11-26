#include <bitset>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#define FRAME_COUNT 256
#define FRAME_SIZE_BYTE 256

#define PAGE_COUNT FRAME_COUNT
#define PAGE_SIZE_BYTE FRAME_SIZE_BYTE

typedef char Memory[FRAME_COUNT][FRAME_SIZE_BYTE];
typedef int PageTable[PAGE_COUNT][2];

namespace
{
	/// Structure representing a logical address
	struct LogicalAddress
	{
		unsigned char page;
		unsigned char offset;
	};
}

/// Reads the 32-bits logical addresses from the file
static void readLogicalAddresses(std::ifstream& file, std::vector<LogicalAddress>& addresses)
{
	if (!file.is_open())
		throw std::logic_error("Stream must be opened.");

	for (std::string line; std::getline(file, line);)
	{
		const auto address = std::stoi(line);

		const auto page = (address >> 8) & 0xFF;
		const auto offset = address & 0xFF;

		addresses.emplace_back(page, offset);
	}
}

/// Reads the given page from the disk and writes the data in the given memory
static void readIntoMemory(std::ifstream& disk, const int page, const int page_size, char* memory)
{
	if (!disk.is_open())
		throw std::logic_error("Stream must be opened.");

	const auto offset = page * page_size;
	disk.seekg(offset, std::ios::beg);

	if (disk.fail())
		throw std::logic_error("Could not read disk from offset '" + std::to_string(offset) + "'.");

	disk.read(memory, page_size);
}

/// Reads the value at the given logical address
static char readValue(const Memory& memory, const PageTable& pageTable, const LogicalAddress& address)
{
	const auto [page, offset] = address;
	const auto frame_index = pageTable[page][0];
	const auto value = memory[frame_index][offset];

	return value;
}

// NE PAS MODIFIER ET UTILISER TEL QUEL DANS LE MAIN
/// Cette fonction créé un masque afin de lire les bits nécessaires.
static unsigned createMask(const unsigned a, const unsigned b)
{
	unsigned r = 0;

	for (unsigned i = a; i <= b; i++)
		r |= 1 << i;

	return r;
}

int main()
{
	// Initialisation et déclarations
	std::ifstream diskFile;
	diskFile.open("resources/simuleDisque.bin");

	// Mémoire physique
	Memory memPhysique = {};

	// Adresses Physiques
	int adressePhysique[1000] = {};

	// Table de page
	PageTable tablePage = {};

	// Adresses Logiques
	std::vector<LogicalAddress> adresseLogique;

	// Lire le fichier d'adresses
	std::ifstream inputFile;
	inputFile.open("resources/addresses.txt");
	readLogicalAddresses(inputFile, adresseLogique);
	inputFile.close();

	// Table de pages
	// Une adresse à la fois, vérifier si elle est dans la table de page
	int counter = 0;
	for (auto [page, offset] : adresseLogique)
	{
		auto& entry = tablePage[page];

		// If already loaded, skip
		if (entry[1] == true)
			continue;

		std::cout << "Page '" << std::to_string(page) << "' non-chargée dans la table." << std::endl;

		// Charger la page 
		readIntoMemory(
			diskFile,
			page,
			PAGE_SIZE_BYTE,
			memPhysique[counter]
		);

		entry[0] = counter;
		entry[1] = true;

		counter++;
	}


	// Calcul de l'adresse physique
	for (auto address : adresseLogique)
	{
		const auto value = readValue(
			memPhysique,
			tablePage,
			address
		);

		std::cout << std::to_string(value) << std::endl;
	}


	// Ecrire le fichier de sortie


	return 0;
}
