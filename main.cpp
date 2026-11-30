#include <bitset>
#include <fstream>
#include <iostream>
#include <list>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#define FRAME_COUNT 256
#define FRAME_SIZE_BYTE 256

#define PAGE_COUNT FRAME_COUNT
#define PAGE_SIZE_BYTE FRAME_SIZE_BYTE

#define BUFFER_COUNT 16

typedef unsigned char PageIndex;
typedef unsigned char FrameIndex;

namespace
{
	/// Reads the given page from the disk and writes the data in the given memory
	void readIntoMemory(std::ifstream& disk, const int page, char* memory)
	{
		if (!disk.is_open())
			throw std::logic_error("Stream must be opened.");

		const auto offset = page * PAGE_SIZE_BYTE;
		disk.seekg(offset, std::ios::beg);

		if (disk.fail())
			throw std::logic_error("Could not read disk from offset '" + std::to_string(offset) + "'.");

		disk.read(memory, FRAME_SIZE_BYTE);
	}

	/// Structure representing a logical address
	struct LogicalAddress
	{
		unsigned char page;
		unsigned char offset;

		explicit LogicalAddress(const int value)
		{
			page = (value >> 8) & 0xFF;
			offset = value & 0xFF;
		}

		/// Gets the 32-bits logical address
		[[nodiscard]] int get() const
		{
			return page << 8 | offset;
		}

		/// Reads the 32-bits logical addresses from the file
		static void read(std::ifstream& file, std::vector<LogicalAddress>& addresses)
		{
			if (!file.is_open())
				throw std::logic_error("Stream must be opened.");

			for (std::string line; std::getline(file, line);)
			{
				const auto address = std::stoi(line);

				addresses.emplace_back(address);
			}
		}
	};

	/// Class responsible to manage memory
	class MemoryManager
	{
		int _pageTable[PAGE_COUNT][2] = {};
		FrameIndex _frameCounter = 0;

		std::list<std::tuple<PageIndex, FrameIndex>> _buffer = {};

		char* _memory;
		const size_t _memorySize;

		std::ifstream& _disk;

		size_t _referenceCount = 0;
		size_t _bufferCatchCount = 0;
		size_t _pageFaultCount = 0;

		/// Adds an entry to the buffer between the given page and the given frame
		void addToBuffer(const PageIndex page, const FrameIndex frame)
		{
			for (auto i = BUFFER_COUNT; i < _buffer.size(); ++i)
				_buffer.pop_back();

			_buffer.emplace_back(page, frame);
		}

		/// Gets the frame of the given page
		std::optional<FrameIndex> getFromBuffer(const PageIndex page)
		{
			auto it = _buffer.begin();

			while (it != _buffer.end())
			{
				const auto current_page = get<0>(*it);

				if (current_page != page)
				{
					++it;
					continue;
				}

				const auto frame = get<1>(*it);

				_buffer.erase(it);
				addToBuffer(frame, page);

				return frame;
			}

			return std::nullopt;
		}

		/// Loads the given page into a frame
		FrameIndex loadPage(const PageIndex page)
		{
			const auto index = _frameCounter;
			_frameCounter++;

			// Load page into frame
			const auto offset = index * FRAME_SIZE_BYTE;

			if (offset >= _memorySize)
				throw std::out_of_range("Attempting to read outside of the allowed range.");

			readIntoMemory(
				_disk,
				page,
				_memory + offset
			);

			return index;
		}

		/// Gets the frame index of the given page or loads it if not found
		FrameIndex getOrLoadPage(const PageIndex page)
		{
			_referenceCount++;

			// if loaded in TLB, skip
			const auto frame = getFromBuffer(page);

			if (frame.has_value())
			{
				_bufferCatchCount++;
				return frame.value();
			}

			auto& entry = _pageTable[page];

			// If already loaded, skip
			if (entry[1] == true)
				return entry[0];

			std::cout << "Page '" << std::to_string(page) << "' non-chargée dans la table." << std::endl;
			_pageFaultCount++;

			const auto index = loadPage(page);

			entry[0] = index;
			entry[1] = true;

			addToBuffer(page, index);

			return entry[0];
		}

	public:
		explicit MemoryManager(char* memory, const size_t size, std::ifstream& disk) :
			_memory(memory),
			_memorySize(size),
			_disk(disk)
		{
		}

		/// Loads the page of the given logical address
		void loadPage(const LogicalAddress& address)
		{
			getOrLoadPage(address.page);
		}

		/// Gets the memory offset of the given logical address
		int getMemoryOffset(const LogicalAddress& address)
		{
			const auto frame = getOrLoadPage(address.page);

			return frame * FRAME_SIZE_BYTE + address.offset;
		}

		/// Gets the rate of page fault between 0 and 1
		[[nodiscard]] double getPageFaultRate() const
		{
			if (_referenceCount == 0)
				return 0;

			return static_cast<double>(_pageFaultCount) / static_cast<double>(_referenceCount);
		}

		/// Gets the rate of buffer catch between 0 and 1
		[[nodiscard]] double getBufferCatchRate() const
		{
			if (_referenceCount == 0)
				return 0;

			return static_cast<double>(_bufferCatchCount) / static_cast<double>(_referenceCount);
		}
	};
}

int main()
{
	// Initialisation et déclarations
	std::ifstream diskFile;
	diskFile.open("resources/simuleDisque.bin");

	// Mémoire physique
	char memPhysique[FRAME_COUNT * FRAME_SIZE_BYTE] = {};

	MemoryManager manager(
		memPhysique,
		sizeof(memPhysique),
		diskFile
	);

	// Adresses Logiques
	std::vector<LogicalAddress> adresseLogique;

	// Lire le fichier d'adresses
	std::ifstream inputFile;
	inputFile.open("resources/addresses.txt");
	LogicalAddress::read(inputFile, adresseLogique);
	inputFile.close();

	// Table de pages
	// Une adresse à la fois, vérifier si elle est dans la table de page
	for (const auto& address : adresseLogique)
	{
		manager.loadPage(address);
	}

	// Calcul de l'adresse physique
	std::ofstream outputFile;
	outputFile.open("sortie.txt");

	for (auto address : adresseLogique)
	{
		const auto offset = manager.getMemoryOffset(address);
		const auto value = memPhysique[offset];

		const auto virtualAddress = address.get();

		outputFile
			<< "Virtuelle : " << std::to_string(virtualAddress)
			<< "\t\tPhysique : " << std::to_string(offset)
			<< "\t\tValeur dec : " << std::to_string(value)
			<< "\t\tValeur bin : " << std::bitset<8>(value).to_string()
			<< std::endl;
	}

	outputFile.close();

	std::cout << "Page Fault Rate: " << std::to_string(manager.getPageFaultRate() * 100) << "%" << std::endl;
	std::cout << "Succès TLB: " << std::to_string(manager.getBufferCatchRate() * 100) << "%" << std::endl;

	return 0;
}
