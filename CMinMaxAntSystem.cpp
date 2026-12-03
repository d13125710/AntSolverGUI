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


#include "CMinMaxAntSystem.h"


//************************************
// Method:    CMinMaxAntSystem
// FullName:  CMinMaxAntSystem::CMinMaxAntSystem
// Access:    public 
// Returns:   
// Qualifier: : CAntSystem(Par , Vdistance)
// Parameter: Parameters & Par
// Parameter: std::vector<std::vector<int> > * Vdistance
//************************************
CMinMaxAntSystem::CMinMaxAntSystem(Parameters& Par , std::vector<std::vector<int> >  *Vdistance)  	
	: CAntSystem(Par , Vdistance) , m_restartAntBestPath(m_noNodes)
{
	 m_restartBestAntTourLength =  (std::numeric_limits<int>::max)();
	 m_lambda = Par.lambda ; // 0.05;
	 m_resetAnt =false;
	 m_restartIteration = 0;
	 m_restartFoundBest = 0;
	 m_updateGb = 25;
}
 //************************************
 // Method:    nodeBranching
 // FullName:  CMinMaxAntSystem::nodeBranching
 // Access:    private 
 // Returns:   double
 // Qualifier:
 // Parameter: double l
 //************************************
inline double CMinMaxAntSystem::nodeBranching(double l) const
{
	return this->m_newPheromoneMatrix->averageLambdaBranchingFactor(l);
}
//************************************
// Method:    updateBestSoFarPath
// FullName:  CMinMaxAntSystem::updateBestSoFarPath
// Access:    virtual public 
// Returns:   bool
// Qualifier:
//************************************
bool CMinMaxAntSystem::updateBestSoFarPath()
{
	// the base class tracks the best to date ant and the best since the last restart (m_RestartBestAnt)
	int restartBestBefore = m_RestartBestAnt.getAntTourLength();
	int bestBefore = m_BestAntToDate.getAntTourLength();
	CAntSystem::updateBestSoFarPath();

	if (m_RestartBestAnt.getAntTourLength() < restartBestBefore)
		m_restartFoundBest = m_iterations;

	// recompute the pheromone limits whenever a new best to date tour is found (as in ACOTSP)
	if (m_BestAntToDate.getAntTourLength() < bestBefore)
		setTrailLimits();
	return true;
}
//************************************
// Method:    setTrailLimits
// FullName:  CMinMaxAntSystem::setTrailLimits
// Access:    private 
// Definition: tau_max = 1 / (rho * L_best). With local search tau_min follows Stuetzle & Hoos:
//             it depends on the number of candidate cities an ant really chooses between
//             (the nearest neighbour list), not on the number of cities. Using m_noNodes there
//             made tau_min tens of times too small on big problems, so MMAS converged too early.
//************************************
void CMinMaxAntSystem::setTrailLimits()
{
	m_trail_max = 1. / ((m_rho) * m_BestAntToDate.getAntTourLength());
	if (m_LocalSearchOpt2 || m_LocalSearchOpt3 || m_LocalSearchGreed)
	{
		double p_x = exp(log(0.05) / m_noNodes);
		double candidates = (double)((m_nnList[0].size() + 1) / 2);
		m_trail_min = m_trail_max * (1. - p_x) / (p_x * candidates);
	}
	else
		m_trail_min = m_trail_max / (2. * m_noNodes);
	m_trail_0 = m_trail_max;
}
//************************************
// Method:    initPheromones
// FullName:  CMinMaxAntSystem::initPheromones
// Access:    public 
// Returns:   void
// Qualifier:
//************************************
void CMinMaxAntSystem::initSystem()
{
	std::vector<size_t>  randomPath = m_pLocalSearch->greedyPath(m_noNodes);
	m_BestAntToDate.setAntsTour(randomPath);
	
	if(m_LocalSearchOpt2)
		m_pLocalSearch->opt2(m_BestAntToDate.getAntsCityTour());
	else if(m_LocalSearchOpt3)
		m_pLocalSearch->opt3(m_BestAntToDate.getAntsCityTour());
	else if(m_LocalSearchGreed)
		m_pLocalSearch->three_opt_first(m_BestAntToDate.getAntsCityTour() , m_nnList);
					
	// make sure the tour is still closed (ends at its start city)
	m_BestAntToDate.getAntsCityTour().resize(m_noNodes+1);
	m_BestAntToDate.getAntsCityTour()[m_noNodes] = m_BestAntToDate.getAntsCityTour()[0];
	m_BestAntToDate.setAntTourLength(this->calculateAntPathLength(m_BestAntToDate));
	setTrailLimits();
	initPheromoneTrails(m_trail_max);
	m_restartIteration = 0;
	m_restartFoundBest = 0;
	m_updateGb = 25;
	m_tourStats.bestTourToDate = m_BestAntToDate.getAntsCityTour();
	m_tourStats.bestTourToDateLenght = m_BestAntToDate.getAntTourLength();


	//added
	initAnts();
	calculateHeuristicMatrix();
	
}	
//************************************
// Method:    initPheromoneTrails
// FullName:  CMinMaxAntSystem::initPheromoneTrails
// Access:    private 
// Returns:   void
// Qualifier: const
// Parameter: double initialValue
//There are variants in the selection of the ants allowed to update pheromones: the best to date ant, 
//or the best for current iteration, or the best after latest reset ant, or the best to date ant for even iterations, 
//and the best for iteration for odd iterations.
//************************************
void CMinMaxAntSystem::initPheromoneTrails(double initialValue) const
 {
	 for (size_t i = 0; i < m_noNodes; i++)
	 {
		 for (size_t j = 0; j <= i; j++) 
		 {
			 m_newPheromoneMatrix->set(i , j , initialValue);
		 }
	 }

	 for(size_t i = 0; i < m_noNodes; i++)
		 m_newPheromoneMatrix->set(i , i , 0);
}
//************************************
// Method:    globalUpdatePheromone
// FullName:  CMinMaxAntSystem::globalUpdatePheromone
// Access:    private 
// Returns:   void
// Qualifier:
// Parameter: const std::vector<size_t> & AntTour
//************************************
void CMinMaxAntSystem::globalUpdatePheromone(const std::vector<size_t> &AntTour)
{
	double Q=1.0;
	double tour_length = calculatePathLength (AntTour); 
	for(size_t city = 1; city < AntTour.size(); city++)
	{
		size_t from = AntTour[city-1];
		size_t to = AntTour[city];
 		// eq 14.2 / 14.3
		double tpadd = (double) (Q/tour_length);
		m_newPheromoneMatrix->add(from , to , tpadd);
	}
}
//************************************
// Method:    checkPheromoneLimits
// FullName:  CMinMaxAntSystem::checkPheromoneLimits
// Access:    public 
// Returns:   void
// Qualifier:
//************************************
void CMinMaxAntSystem::checkPheromoneLimits()
{
	for (size_t i = 0; i < m_noNodes ; i++) 
	{
		for (size_t j = 0; j < i; j++) 
		{
			double value =  m_newPheromoneMatrix->get(i,j);
			if ( value < m_trail_min)
				m_newPheromoneMatrix->set(i,j , m_trail_min);
			else if ( value > m_trail_max )
				m_newPheromoneMatrix->set(i,j , m_trail_max);
		}
	}
}
//************************************
// Method:    updatePheromones
// FullName:  CMinMaxAntSystem::updatePheromones
// Access:    public 
// Returns:   void
// Qualifier:
//************************************
void CMinMaxAntSystem::update()
{
	//end of ants walk
	evaporateAllPhero();

	// Which ant deposits pheromone (Stuetzle & Hoos / ACOTSP): the iteration best ant, except every
	// m_updateGb iterations, when the best since the last restart (or, late in a long run, the best to
	// date) ant deposits. With local search m_updateGb shrinks from 25 to 1 as the run since the last
	// restart gets longer, which moves the search from exploration to exploitation.
	if (this->m_iterations % m_updateGb)
		globalUpdatePheromone(m_pBestAntItt->getAntsCityTour());
	else if (m_updateGb == 1 && (m_iterations - m_restartFoundBest > 50))
		globalUpdatePheromone(m_BestAntToDate.getAntsCityTour());
	else
		globalUpdatePheromone(m_RestartBestAnt.getAntsCityTour());

	bool localSearch = m_LocalSearchOpt2 || m_LocalSearchOpt3 || m_LocalSearchGreed;
	if (localSearch)
	{
		unsigned long sinceRestart = m_iterations - m_restartIteration;
		if (sinceRestart < 25)
			m_updateGb = 25;
		else if (sinceRestart < 75)
			m_updateGb = 5;
		else if (sinceRestart < 125)
			m_updateGb = 3;
		else if (sinceRestart < 250)
			m_updateGb = 2;
		else
			m_updateGb = 1;
	}
	else
		m_updateGb = 25;

	// restart the pheromone trails when the search has converged and stopped improving
	unsigned long noImprovementLimit = localSearch ? 250 : 150;
	if ( m_iterations - m_restartFoundBest > noImprovementLimit )
	{
		double branchingFactor = nodeBranching(m_lambda);
		double  branch_fac = 1.00001;
		if ( (branchingFactor < branch_fac)) 
		{
			m_RestartBestAnt.setAntTourLength( (std::numeric_limits<int>::max)());
			initPheromoneTrails(m_trail_max);
			m_restartIteration = m_iterations;
			m_restartFoundBest = m_iterations;
			irreationSinceLastBest =0;
		}
	}
	checkPheromoneLimits();
	calculateHeuristicMatrix();
}
//************************************
// Method:    ~CMinMaxAntSystem
// FullName:  CMinMaxAntSystem::~CMinMaxAntSystem
// Access:    virtual public 
// Returns:   
// Qualifier:
// Parameter: void
//************************************
CMinMaxAntSystem::~CMinMaxAntSystem(void)
{
	
}
