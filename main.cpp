#include <bitset>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#define FRAME_COUNT 256
#define PAGE_COUNT FRAME_COUNT
#define PAGE_SIZE_BYTE 256

namespace
{
	/// Structure representing a logical address
	struct LogicalAddress
	{
		int16_t page;
		int16_t offset;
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

/// Cette fonction retourne la valeur du byte signé
int fct_SignedByte(int page, int offset)
{
	// Ouvrir le fichier binaire

	unsigned int LENGTH = 1; // Le byte signé a une longueur de 1 byte

	nomduFichier.seekg(...); // Trouver l'endroit correspondant au byte signé dans le fichier
	nomduFichier.read(...); // Lire cet emplacement

	// Fermer le fichier

	// Retourner la valeur du byte signé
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

	// Mémoire physique
	int memPhysique[256] = {};

	// Adresses Physiques
	int adressePhysique[1000] = {};

	// Table de page
	int tablePage[PAGE_SIZE_BYTE][2] = {};

	// Adresses Logiques
	std::vector<LogicalAddress> adresseLogique;

	// Lire le fichier d'adresses
	std::ifstream inputFile;
	inputFile.open("resources/addresses.txt");
	readLogicalAddresses(inputFile, adresseLogique);
	inputFile.close();

	// Traduire l'adresse physique en adresse logique
	// 1. Traduire l'entier en bits

	// Stocker les nombres binaires dans un vecteur
	std::vector<int> bits_offset, bits_page; // Un vecteur pour les bits de page et un autre pour les bits d'offset

	// Crééer un masque pour lire juste les bits 0 à 7 (offset)
	unsigned r = 0;
	r = createMask(0, 7);

	// Créer un masque pour lire juste les bits 8 à 15 (page)
	unsigned r2 = 0;
	r2 = createMask(8, 15);

	// Boucler sur les 1000 adresses
	for (int i = 0; i < adresseLogique.size(); i++)
	{
		// Traduire en bits, EXEMPLE
		std::bitset<16> A = adresseLogique[i];
		// EXEMPLE DE SYNTAXE POUR UTILISER LE MASQUE
		result = r & A;


		// ETC...

		// Vecteurs de page et d'offset

		bits_page.push_back(std::stoi(..., nullptr, 2));
		bits_offset.push_back(std::stoi(..., nullptr, 2));
	}


	// Table de pages
	// Une adresse à la fois, vérifier si elle est dans la table de page

	for (int i = 0; i < bits_page.size(); i++)
	{
		if (tablePage[bits_page[i]][1] != 1)
		{
			std::cout << "Page non-chargée dans la table" << std::endl;
			// Charger la page 
		}
	}


	// Calcul de l'adresse physique
	for (int i = 0; i < bits_page.size(); i++)
	{
		// Construire en bits et traduire en décimal

		// Obtenir la valeur du byte signé
		... = fct_SignedByte(bits_page[i], bits_offset[i]);
	}


	// Ecrire le fichier de sortie


	return 0;
}
