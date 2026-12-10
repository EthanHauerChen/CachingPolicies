//#include <bits/stdc++.h> 
#include <list>
#include <unordered_map>
#include <iostream>
#include <fstream>
#include <ctime>
#include <stdio.h>
#include <string.h>
#include "policies/lru.h"
#include "policies/lfu.h"
//#include "lfu.h"
//#include "arc.h"
//#include "mq.h"
//#include "mru.h"
//#include "lecar.h"
//#include "harc.h"
//#include "exp.h"
#define CACHESIZE 1 // in GB
static const char* pgmname;
using namespace std; 

void usage()
{
	fprintf(stderr,
		"Usage: %s -m <cache policy> -i <1:TCP/2:MSR> -f <filename>\n\n\
		-m <cache policy>  LRU, MRU, LFU, MQ, ARC, LeCar, Exp ...\n\
		-f <TCP or MSR> 1: TPC 2: MSR traces\n\
		-i <filename> \n\
		-s <cacheSize> \n\
		", pgmname);
	exit(1);
}

void executeLRU(char* filename, int csize, int trace_type, string cache_policy)
{
    // read timestamp
	double timestamp2;
    long long int timestamp;
	string device;
	int disk;
	string rwtype;
	long long int offset;
	int size;
    string temp1;
	string temp2;
	string temp3;
	string temp4;
	string temp5;
	string temp6;
	string temp7;

    // open trace file
	std::ifstream myfile(filename);
	std::cout <<"File: "<< filename<< " "<<"Policy: "<<cache_policy<< "  " <<"Cache size: "<< csize <<std::endl;
	int count = 0;
	//LRU example

		LRUCache ca(csize);
		if (myfile.is_open()) {
			while(!myfile.eof())
			{
			    
				if(trace_type == 2){  // for MSR traces                
					getline(myfile,temp1,','); //timestamp
					getline(myfile,temp2,',');  //device
					getline(myfile,temp3,',');  //disk
					getline(myfile,temp4,','); //read or write
					getline(myfile,temp5,',');  //offset   
					getline(myfile,temp6,',');  //request size
					getline(myfile,temp7);  // response time, discard. we don't care about it in this project
					if (!temp1.empty()){
					   
					    timestamp = std::stoll(temp1);
					    
					    device = temp2;
					    disk = std::stoi(temp3);
					    rwtype = temp4;
					    offset = std::stoll(temp5);;
					    size = std::stoi(temp6);
					    //temp7 = std::stoi(temp7);
					    
					    //request unit: 0.5KB 
					    ca.referRequest(offset, size, rwtype);
					    //std::cout << timestamp<< " "<< device<<" "<< disk<<" "<< rwtype<<" " <<offset<<" " <<size<<" " <<temp7<< std::endl;
					    //std::cout << count<< " " << temp1<< " "<< temp2<<" "<< temp3<<" "<< temp4<<" "<<temp5<<" "<<temp6<<" "<<temp7<< std::endl;
					    count = count + 1; 
					    
					    
					}
			       
			    	}else{    // not using TPC-H traces for this project
					// while (myfile >> timestamp2 >> key >> AccessPattern) {
					//     ca.refer(key, rwtype);
				// }
			    }

			}
		}else{
		    std::cerr << "error: unable to open input file" << std::endl;
			exit(-1);
		}


		// print cache hit

		ca.cachehits();
		std::cout << std::endl;
		// close the input file 
		myfile.close();
}

void executeLFU(char* filename, int csize, int trace_type, string cache_policy)
{
    // read timestamp
	double timestamp2;
    long long int timestamp;
	string device;
	int disk;
	string rwtype;
	long long int offset;
	int size;
    string temp1;
	string temp2;
	string temp3;
	string temp4;
	string temp5;
	string temp6;
	string temp7;

    // open trace file
	std::ifstream myfile(filename);
	std::cout <<"File: "<< filename<< " "<<"Policy: "<<cache_policy<< "  " <<"Cache size: "<< csize <<std::endl;
	int count = 0;
	//LRU example

		LFUCache ca(csize);
		if (myfile.is_open()) {
			while(!myfile.eof())
			{
			    
				if(trace_type == 2){  // for MSR traces                
					getline(myfile,temp1,','); //timestamp
					getline(myfile,temp2,',');  //device
					getline(myfile,temp3,',');  //disk
					getline(myfile,temp4,','); //read or write
					getline(myfile,temp5,',');  //offset   
					getline(myfile,temp6,',');  //request size
					getline(myfile,temp7);  // response time, discard. we don't care about it in this project
					if (!temp1.empty()){
					   
					    timestamp = std::stoll(temp1);
					    
					    device = temp2;
					    disk = std::stoi(temp3);
					    rwtype = temp4;
					    offset = std::stoll(temp5);;
					    size = std::stoi(temp6);
					    //temp7 = std::stoi(temp7);
					    
					    //request unit: 0.5KB 
					    ca.referRequest(offset, size, rwtype);
					    //std::cout << timestamp<< " "<< device<<" "<< disk<<" "<< rwtype<<" " <<offset<<" " <<size<<" " <<temp7<< std::endl;
					    //std::cout << count<< " " << temp1<< " "<< temp2<<" "<< temp3<<" "<< temp4<<" "<<temp5<<" "<<temp6<<" "<<temp7<< std::endl;
					    count = count + 1; 
					    
					    
					}
			       
			    	}else{    // not using TPC-H traces for this project
					// while (myfile >> timestamp2 >> key >> AccessPattern) {
					//     ca.refer(key, rwtype);
				// }
			    }

			}
		}else{
		    std::cerr << "error: unable to open input file" << std::endl;
			exit(-1);
		}


		// print cache hit

		ca.cachehits();
		std::cout << std::endl;
		// close the input file 
		myfile.close();
}

int main(int argc, char* argv[])
{

	//HARCCache ca(10);
	
	//note: the block size is 512bytes
	//int start_s = clock();
	// initialize the cache table, suppose the cache size is 30GB, the "csize" = 30GB / 16KB (each page is 16KB) =  
	//LRUCache ca(CACHESIZE*1024*1024*2);
	srand((unsigned int)time(NULL));


	// read key (or offset or address)
	long long int key;
	int j = 0;
	pgmname = argv[j++];
	string cache_policy;
	int trace_type = 0;
	char AccessPattern;
	char* filename;
	std::string operation = "Write";

	int csize;

	bool LRU = false;
	bool MRU = false; 
	bool LFU = false; 
	bool MQ = false;
	bool ARC = false;
	bool LeCaR = false; 
	bool HARC = false;
	bool Exp = false;


	if(j >= argc)
	{
	    usage();
	}

    // parse commandline args
	while(j < argc)
	{
        // cache policy
		if(strcmp(argv[j], "-m") == 0)
		{
		    if(++ j >= argc)
		    {
                fprintf(stderr, "Input caching policy\n");
                usage();
		    }
		    cache_policy = argv[j++];
		    if(cache_policy == "LRU") LRU = true;    //LRUCache ca(CACHESIZE*1024*1024*2);
		    else if(cache_policy == "LFU") LFU = true; //LFUCache ca(CACHESIZE*1024*1024*2);
		    else if(cache_policy == "ARC") ARC = true; //ARCache ca(CACHESIZE*1024*1024*2);
		    else if(cache_policy == "MRU")  MRU = true; //MRUCache ca(CACHESIZE*1024*1024*2);
		    else if(cache_policy == "MQ") MQ = true; //MQCache ca(CACHESIZE*1024*1024*2);
		    else if(cache_policy == "LeCaR") LeCaR = true;//LeCaRCache ca(CACHESIZE*1024*1024*2);
		    else if(cache_policy == "HARC") HARC = true;//LeCaRCache ca(CACHESIZE*1024*1024*2);
		    else if(cache_policy == "Exp") Exp = true;//ExpCache ca(CACHESIZE*1024*1024*2);
		    else{
                fprintf(stderr, "Wrong cache type\n");
                usage();
		    }
		}
        // trace type
		else if (strcmp(argv[j], "-f") == 0) {
			if(++ j >= argc)
			{
			    fprintf(stderr, "1: TPC-H  2: MSR traces\n");
			    usage();
			}

			trace_type = atoi(argv[j++]);
		}
        // trace name
        else if(strcmp(argv[j], "-i") == 0) {
            if(++ j >= argc)
            {
                fprintf(stderr, "supply trace file to -i\n");
                usage();
            }
            filename = argv[j++];
            //break;
        } 
        // cache size
        else if (strcmp(argv[j], "-s") == 0) {

				if(++ j >= argc)
				{
				    fprintf(stderr, "missing cache size\n");
				    usage();
				}
				csize = atoi(argv[j++]);
				break;

		} else{
            fprintf(stderr, "missing option\n");
            usage();
            
        }
	}

    // append trace filename to file on new line
	std::ofstream result("ExperimentalResult.txt", std::ios_base::app);
	if (result.is_open()) { 
		result <<  filename << " ";			
	}
	result.close();

    // executing caching policy
    if (LRU) executeLRU(filename, csize, trace_type, cache_policy);
    else if (LFU) executeLFU(filename, csize, trace_type, cache_policy);
    // else if (ARC) executeARC();
    // else if (MRU) executeMRU();
    // else if (MQ) executeMQ();
    // else if (LeCaR) executeLeCaR();
    // else if (HARC) executeHARC();
    // else if (Exp) executeExp();
	else{

		std::cerr << "cannot find a proper cache policy" << std::endl;
	}


	return 0;
}
