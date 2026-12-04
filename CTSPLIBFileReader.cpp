
//************************************
// written by Gareth Hunter DIT Kevin Street artefact's for dissertation 
// MSc advanced software engineering Aug 2014
// The artefacts are available under the GNU license for download and modification
// any questions please email me at gar_hunter@yahoo.com
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
// ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
// WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
// DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
// DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
// (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
// LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
// ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
// SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
//************************************
#include "StdAfx.h"
#include "StdAfx.h"
#include "CTSPLIBFileReader.h"




std::string::size_type sz;     // alias of size_t
 

//************************************
// Method:    CTSPLIBFileReader
// FullName:  CTSPLIBFileReader::CTSPLIBFileReader
// Access:    public 
// Returns:   
// Qualifier:
// Parameter: const string & str
//************************************
CTSPLIBFileReader::CTSPLIBFileReader(const string &str)
{
	Init(str);
}

//************************************
// Method:    ShowSolution
// FullName:  CTSPLIBFileReader::ShowSolution
// Access:    public 
// Returns:   double
// Qualifier:
//************************************
double CTSPLIBFileReader::ShowSolution()
{
	std::ifstream m_solutionFile; 
	m_solutionFile.open(m_fileName + ".opt.tour");
	bool Read = false;
	std::vector<int>  strVector;
	double distance = 0;

	if(m_solutionFile.is_open())
	{
		m_solutionFile.setf(ios::skipws);

		while(!m_solutionFile.eof() && m_solutionFile.good())
		{
			//we need to read up to the newline
			getline(m_solutionFile , m_sInput , '\n');
						
			if(Read)
			{
				//split up the input into tokens of whit spaces
				Tk ti(m_sInput.c_str() , TokenFinder(" ")); // find white spaces
						
				while( ti != Tk()) // skip the first as format in "place" , distance , distance , dont need the first
				{
					//convert the string to a double
					int position = std::stoi(*ti,&sz);
					if(position == -1)
					{
						Read = false;
						break;
					}
					strVector.push_back(position - 1); //our arrays start at 0
					++ti;
				}
				
			}
			//start of the COORDS in the TSP format , so read the coords from here....
			if(m_sInput == "TOUR_SECTION")
				Read = true;
		}
		m_solutionFile.close();	
		// need a tour of at least 2 cities, all of them inside the loaded problem
		if(strVector.size() < 2)
			return 0;
		for(size_t  i = 0; i < strVector.size() ; i++)
		{
			if(strVector[i] < 0 || strVector[i] >= (int)m_theMatrix.size())
				return 0;
		}
		int start = 0, end = 0;

		for(size_t  i = 1; i < strVector.size() ; i++)
		{
			start = strVector[i-1];
			end = strVector[i];
			distance += ReadMatrix(start , end);
		}
		//get the last city to first..
		distance += ReadMatrix(end, strVector[0]);
	
	}


	return distance;
}

// remove leading and trailing spaces, tabs and carriage returns
static std::string trimToken(const std::string &str)
{
	const char *ws = " \t\r\n";
	std::string::size_type first = str.find_first_not_of(ws);
	if(first == std::string::npos)
		return std::string();
	std::string::size_type last = str.find_last_not_of(ws);
	return str.substr(first, last - first + 1);
}

//************************************
// Method:    Read
// FullName:  CTSPLIBFileReader::Read
// Access:    public 
// Returns:   bool  false if the file could not be read or is a format we do not support
// Qualifier:
//************************************
bool CTSPLIBFileReader::Read()
{
	bool status = true;
	bool ReadCoords = false;

	maxx =-1;
	minx=(std::numeric_limits<int>::max)();
	miny=(std::numeric_limits<int>::max)();
	maxy=-1;

	if(!m_inFileStream.is_open())
		return false;

	m_inFileStream.setf(ios::skipws);
	while(!m_inFileStream.eof() && m_inFileStream.good())
	{
		//we need to read up to the newline
		getline(m_inFileStream , m_sInput , '\n');
		m_sInput = trimToken(m_sInput);
		if(m_sInput.empty())
			continue;
		if(m_sInput == "EOF")
			break;

		// a line starting with a letter is a keyword, which ends the coordinate section
		if(ReadCoords && isalpha((unsigned char)m_sInput[0]))
			ReadCoords = false;

		if(ReadCoords)
		{
			//split up the input into tokens of white spaces
			Tk ti(m_sInput.c_str() , TokenFinder(" ")); // find white spaces
			Coords cd;
			try
			{
				while( ti++ != Tk()) // skip the first as format in "place" , distance , distance , dont need the first
				{
					//convert the string to a double
					cd.x = std::stod (*ti,&sz);
					++ti; //get the next token
					cd.y = std::stod (*ti,&sz);
					//add the struct to the vector to to be stored
					m_coordsVector.push_back(cd);
					++ti;

					// Get node extremities
					if ( cd.x > maxx ) maxx = static_cast<int>(cd.x);
					if ( cd.y > maxy ) maxy = static_cast<int>(cd.y);
					if ( cd.x < minx ) minx = static_cast<int>(cd.x);
					if ( cd.y < miny ) miny = static_cast<int>(cd.y);	
				}
			}
			catch (const std::exception &)
			{
				// a line that is not "id x y" means the file is not in a format we can read
				status = false;
				break;
			}
			continue;
		}

		std::size_t found = m_sInput.find("EDGE_WEIGHT_TYPE");
		if(found!=std::string::npos)
		{
			//find the type ..
			std::string type;
			std::size_t colon = m_sInput.find(':');
			if(colon != std::string::npos)
				type = trimToken(m_sInput.substr(colon + 1));

			delete p_mDistanceCalculator;
			p_mDistanceCalculator = 0;
			if(type == "EUC_2D")
				p_mDistanceCalculator =new CRoundDistance();
			else if(type == "CEIL_2D")
				p_mDistanceCalculator = new CCeilDistance();
			else if(type == "GEO")//geo_distance
				p_mDistanceCalculator = new CGeoDistance();
			else if(type == "ATT")//att_distance
				p_mDistanceCalculator = new CAttDistance();
			else if(type == "EXPLICIT")
			{
				// explicit distance matrices (e.g. bayg29, brg180) have no city coordinates to draw
				status = false;
				break;
			}
			else
				p_mDistanceCalculator = new CEuclidianDistance();
		}
		//start of the COORDS in the TSP format , so read the coords from here....
		if(m_sInput == "NODE_COORD_SECTION")
			ReadCoords = true;
	}

	if(status && p_mDistanceCalculator == 0)
		p_mDistanceCalculator = new CEuclidianDistance();
	// a tour needs at least 3 cities
	if(m_coordsVector.size() < 3)
		status = false;

	if(status)
		calculateDistanceMatrix();
	else
	{
		m_coordsVector.clear();
		m_theMatrix.clear();
	}

	delete p_mDistanceCalculator;
	p_mDistanceCalculator=0;
	m_inFileStream.close();

	return status;
}

bool CTSPLIBFileReader::ReadPoint()
{
	bool status = true;
	bool ReadCoords = false;

	maxx =-1;
	minx=(std::numeric_limits<int>::max)();
	miny=(std::numeric_limits<int>::max)();
	maxy=-1;



	if(m_inFileStream.is_open())
	{
		m_inFileStream.setf(ios::skipws);
		while(!m_inFileStream.eof() && m_inFileStream.good())
		{
			//we need to read up to the newline
			getline(m_inFileStream , m_sInput , '\n');
	
			//split up the input into tokens of whit spaces
			m_sInput = trimToken(m_sInput);
			if(m_sInput.empty())
				continue;
			Tk ti(m_sInput.c_str() , TokenFinder(" ")); // find white spaces
			Coords cd;
			try
			{
				while( ti != Tk()) // skip the first as format in "place" , distance , distance , dont need the first
				{
					//convert the string to a double
					cd.x = std::stod (*ti,&sz);
					++ti; //get the next token
					cd.y = std::stod (*ti,&sz);
					//add the struct to the vector to to be stored
					m_coordsVector.push_back(cd);
					++ti;

					// Get node extremities
					if ( cd.x > maxx ) maxx = static_cast<int>(cd.x);
					if ( cd.y > maxy ) maxy = static_cast<int>(cd.y);
					if ( cd.x < minx ) minx = static_cast<int>(cd.x);
					if ( cd.y < miny ) miny = static_cast<int>(cd.y);	
				}
			}
			catch (const std::exception &)
			{
				// not a line of "x y" numbers
				status = false;
				break;
			}
		}
		// a tour needs at least 3 cities
		if(m_coordsVector.size() < 3)
			status = false;
		if(status)
		{
			p_mDistanceCalculator = new CEuclidianDistance();
			calculateDistanceMatrix();
		}
		else
		{
			m_coordsVector.clear();
			m_theMatrix.clear();
		}

		delete p_mDistanceCalculator;
		p_mDistanceCalculator=0;
		m_inFileStream.close();
		
	}
	else
		status = false;

	return status;

}

void CTSPLIBFileReader::calculateDistanceMatrix()
{
	if(p_mDistanceCalculator)
	{
		size_t Vsize = m_coordsVector.size();
		m_theMatrix.resize(m_coordsVector.size());
		for(size_t i = 0 ; i< Vsize ; i++)
			m_theMatrix[i].resize(Vsize);
		
		for (size_t i=0; i<m_coordsVector.size(); i++) 
		{
			for (size_t j=0; j<m_coordsVector.size(); j++)
				m_theMatrix[i][j]  = (int) p_mDistanceCalculator->calculate(m_coordsVector[i].x, m_coordsVector[i].y, m_coordsVector[j].x, m_coordsVector[j].y);
			
		}
	}
}

CTSPLIBFileReader::~CTSPLIBFileReader(void)
{
	if(p_mDistanceCalculator)
		delete p_mDistanceCalculator;
}

