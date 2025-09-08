#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <limits.h>


typedef struct {
        int pageNo;
        int modified; //diry bit
        int time_counter; //lru
        int clock_bit; // clock
} page;

//for lru
int global_time_counter = 0;

//for fifo
int pointer_fifo = 0;

// for clock
int pointer_clock = 0;




enum    repl { random_algo, fifo, lru, clock_algo};
int     createMMU( int);
int     checkInMemory( int ) ;
int     allocateFrame( int ) ;
page    selectVictim( int, enum repl) ;
const   int pageoffset = 12;            /* Page size is fixed to 4 KB */
int     numFrames ;

page *p_table;


/* Creates the page table structure to record memory allocation */
int     createMMU (int frames)
{	

	p_table = (page*)malloc(frames * sizeof(page));
	//error handler
	if(p_table == NULL)
	{
		return -1;
	}

	 //initilise array as the page table

	for(int i = 0; i < frames; i++)
	{
		p_table[i].pageNo = -1;
		p_table[i].modified = 0;
		p_table[i].time_counter = global_time_counter;
		p_table[i].clock_bit = 0; //initially set to 0 when creating a new frame.
	}
      
        return 0;
}

/* Checks for residency: returns frame no or -1 if not found */
int     checkInMemory( int page_number)
{
        // to do
        //go through each frame and see if it matches page_number
        for(int i = 0; i < numFrames; i++)
        {
        	if(p_table[i].pageNo == page_number)
        	{
        		global_time_counter++; //increment the global time counter to keep track of the oldest time
        		p_table[i].time_counter = global_time_counter; 
        		p_table[i].clock_bit = 1; // if a page is referenced set the bit to 1.
        	
        		return i; // if match return the frame number.
        	}
        }

        return -1; //return -1 if not in memory
}

/* allocate page to the next free frame and record where it put it */
int     allocateFrame( int page_number)
{
        // to do

        for(int i = 0; i < numFrames; i ++)
        {
        	if(p_table[i].pageNo == -1)// if there is an empty spot.
        	{	
        		global_time_counter++; // increment the global time counter to keep track of the oldest time
        		p_table[i].pageNo = page_number; //set the empty spot to the frame number
        		p_table[i].modified = 0; 
        		p_table[i].time_counter = global_time_counter;
        		p_table[i].clock_bit = 1; //newly allocated page always have a second chance.
        		
        		return i;

        	}
        }
        return -1 ;
}

/* Selects a victim for eviction/discard according to the replacement algorithm,  returns chosen frame_no  */
page    selectVictim(int page_number, enum repl  mode )
{
        page    victim;

       	if(mode == lru)
       	{
       		int old_time = global_time_counter; 

       		int old_frame = 0;

       		//find the oldest time.
       		for(int i = 0; i < numFrames; i ++)
       		{
       			if(p_table[i].time_counter < old_time)
       			{
       					old_time = p_table[i].time_counter;
       					old_frame = i;
       			}
       		}

       		//selected victim has the oldest time in the frame
       		victim = p_table[old_frame];

       		//page with the oldest time get replaced by a new page and new time counter
       		p_table[old_frame].pageNo = page_number;
        	p_table[old_frame].modified = 0;
        	global_time_counter++;
        	p_table[old_frame].time_counter = global_time_counter;

       	}
       	else if(mode == fifo)
       	{	
       		//the most recent frame always contain the first arrived page.

       		victim = p_table[pointer_fifo];

       		//replace the page with a new page.
       		p_table[pointer_fifo].pageNo = page_number;
       		p_table[pointer_fifo].modified = 0;
       		pointer_fifo++;

       		//when pointer reaches the end, reset it and start from the beginning.
       		if(pointer_fifo > numFrames-1)
       		{
       			pointer_fifo = 0;
       		}
       		
       	}
       	else if(mode == clock_algo)
       	{
       		

       		while(1)
       		{
       			victim = p_table[pointer_clock];

       			if(victim.clock_bit == 1) //second chance 
       			{	
       				//set the use bit to 0 and go to the next frame.
       				p_table[pointer_clock].clock_bit = 0;

       				pointer_clock++;
       				//pointer increment in a clock way, going around a circle.
       				pointer_clock = pointer_clock % numFrames;

       			}
       			else if(victim.clock_bit == 0)
       			{	

       				//victim is the page with the use bit set to 0.
       				victim = p_table[pointer_clock];

       				//replace the old page with a new page.
       				p_table[pointer_clock].pageNo = page_number;
       				p_table[pointer_clock].modified = 0;
       				p_table[pointer_clock].clock_bit = 1;

       				pointer_clock++;

       				pointer_clock = pointer_clock  % numFrames;

       				//exit out of while loop and return the victim when the victim is found
       				break;
 
       			}
       			
       		}

       	} 
       	else if(mode == random_algo)
       	{
       		int frame_to_replace = rand() % numFrames;
       		
       		victim = p_table[frame_to_replace];

       		//replace with a new page
       		p_table[frame_to_replace].pageNo = page_number;
       		p_table[frame_to_replace].modified = 0;
       	}


       			
        return victim;
}

		
int main(int argc, char *argv[])
{
  
	char	*tracename;
	int	page_number,frame_no, done ;
	int	do_line, i;
	int	no_events, disk_writes, disk_reads;
	int     debugmode;
 	enum	repl  replace;
	int	allocated=0; 
	int	victim_page;
        unsigned address;
    	char 	rw;
	page	Pvictim;
	FILE	*trace;


        if (argc < 5) 
        {
             printf( "Usage: ./memsim inputfile numberframes replacementmode debugmode \n");
             exit ( -1);
	}
	else 
	{

        		tracename = argv[1];	

			trace = fopen( tracename, "r"); 

			//earror handler
			if (trace == NULL ) 
			{
	            	 	printf( "Cannot open trace file %s \n", tracename);
             			exit ( -1);
			}


			numFrames = atoi(argv[2]);

       	 		if (numFrames < 1) 
        		{
           			printf( "Frame number must be at least 1\n");
           		 	exit ( -1);
        		}


		        if (strcmp(argv[3], "lru\0") == 0)
		        {
		        	replace = lru;
		        }
		        else if (strcmp(argv[3], "rand\0") == 0)
		        {
		        	replace = random_algo;
		        }
		        else if(strcmp(argv[3], "clock\0") == 0)
		        {
		        	replace = clock_algo;	
		        }
		        else if(strcmp(argv[3], "fifo\0") == 0)
		        {
		        	replace = fifo;
		        }
		        else
		        {
		        	printf( "Replacement algorithm must be rand/fifo/lru/clock  \n");
             			exit ( -1);
		        }
           
		        if (strcmp(argv[4], "quiet\0") == 0)
		        {
		            	debugmode = 0;
		        }
			else if (strcmp(argv[4], "debug\0") == 0)
			{	
		           	 debugmode = 1;
			}
		        else 
			{
		            	printf( "Replacement algorithm must be quiet/debug  \n");
		             	exit ( -1);
			}

	}
	

	done = createMMU (numFrames);

	// error handler
	if (done == -1 ) 
	{
		 printf( "Cannot create MMU" ) ;
		 exit(-1);
        }


	no_events = 0 ;
	disk_writes = 0 ;
	disk_reads = 0 ;

        do_line = fscanf(trace,"%x %c",&address,&rw); // return 2 (the number of arguments)


	while (do_line == 2)
	{
		page_number =  address >> pageoffset; //removing offset part and leaving only the page number

		frame_no = checkInMemory(page_number) ;    /* ask for physical address */

		if (frame_no == -1 ) // if not in the frame,
		{
		  	disk_reads++ ;			/* Page fault, need to load it into memory */
		  	
		  	if (debugmode) 
		  	{
		  		printf( "Page fault %8d \n", page_number) ;
		  	}
		    

		  	if (allocated < numFrames)  			/* allocate it to an empty frame */
		   	{
                   	  	frame_no = allocateFrame(page_number);
		    	 	allocated++;
                   	}
                   	//if frame is full, call replacement algorithm.
                   	else
                   	{
		      		Pvictim = selectVictim(page_number, replace) ;   /* returns page number of the victim  */
                   		

		      		frame_no = checkInMemory(page_number) ;    /* find out the frame the new page is in */
		 		  
		 		if (Pvictim.modified)           /* need to know victim page and modified  */
	 	      		{
                      			disk_writes++;			    
                      			if (debugmode)
                      			{
                      				printf( "Disk write %8d \n", Pvictim.pageNo) ;
                      			} 
                      		}	
		   		else
		   		{

                      			if(debugmode)
                      			{
                      				printf( "Discard    %8d \n", Pvictim.pageNo) ;
                      			} 
		   		}

		   	}

		}


		if (rw == 'R')
		{
		    if (debugmode)
		    {
		    	printf( "reading    %8d \n", page_number) ;
		    } 
		}
		else if (rw == 'W')
		{
		    
		    // mark page in page table as written - modified  
			//set the memory trace with 'W' to to modified.
			p_table[frame_no].modified = 1;

		  	 if (debugmode) 
		    	{
		    		printf( "writting   %8d \n", page_number) ;
			}
		}

		else 
		{
		      printf( "Badly formatted file. Error on line %d\n", no_events+1); 
		      exit (-1);
		}

		no_events++;
        	do_line = fscanf(trace,"%x %c",&address,&rw);

		

	}

	printf( "total memory frames:  %d\n", numFrames);
	printf( "events in trace:      %d\n", no_events);
	printf( "total disk reads:     %d\n", disk_reads);
	printf( "total disk writes:    %d\n", disk_writes);
	printf( "page fault rate:      %.4f\n", (float) disk_reads/no_events);

	free(p_table);

	return 0;

}

				
