local Cleaner = {}
Cleaner.__index = Cleaner
function Cleaner.new() return setmetatable({ _jobs = {} }, Cleaner) end
function Cleaner:Add(job)
	table.insert(self._jobs, job)
	return job
end
function Cleaner:Clean()
	for i = #self._jobs, 1, -1 do
		local job = self._jobs[i]
		self._jobs[i] = nil
		local kind = typeof(job)
		if kind == "function" then job()
		elseif kind == "RBXScriptConnection" then job:Disconnect()
		elseif kind == "Instance" then job:Destroy()
		elseif kind == "thread" then task.cancel(job)
		elseif type(job) == "table" and job.Clean then job:Clean()
		else error("cannot clean a " .. kind) end
	end
end
return Cleaner
